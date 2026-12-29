"""Plays the campaign of repair missions many times: pace, windows, parts, dead ends.

    python3 Tools/Balance/campaign_sim.py               # every player, 60 games of 3 hours (about 15 s)
    python3 Tools/Balance/campaign_sim.py --trace 1     # the story of one game
    python3 Tools/Balance/campaign_sim.py --check       # exit code 1 when a rule below is broken

Reads the tables of Content/Python/campaign_content.py and the zones of dispatch_content.py: run it again
after any change there. The rules of MissionCampaignSubsystem.cpp are copied here (_tick, _open, _end,
_lose): change both together. Travel, fights and searches are assumptions, not measures: nobody has
played these missions yet. The levels do not exist either, so the way to a zone comes from its travel
cost. Only the campaign is simulated: random incidents, Dispatch teams and shared stocks are not.
"""
import argparse
import random
import statistics
import sys
from multiprocessing import Pool

from game_data import script_table

SCRIPT = "campaign_content.py"
NODES = script_table(SCRIPT, "NODES")
PACE = script_table(SCRIPT, "PACE")
PARTS = script_table(SCRIPT, "PARTS")
# script_table gives lists, never tuples.
MISSIONS = {m["asset"]: m for m in script_table(SCRIPT, "MISSIONS")}
REPAIRS = {r["tag"]: r for r in script_table(SCRIPT, "REPAIRS")}
ZONES = {z[0]: z for z in script_table("dispatch_content.py", "ZONES")}

# ---- Assumptions --------------------------------------------------------------------------------
WALK_PER_COST = 9.0                       # seconds one way per point of travel cost (same as profiles.py)
OTHER_COSTS = {"Zone.Quarter.Tech": 4, "Zone.Engine": 14}   # no Zone Definition
OTHER_DANGER = {"Zone.Quarter.Tech": 0.3, "Zone.Engine": 0.7}
BETWEEN_POINTS = 12.0                     # seconds of walk between two points of a mission
SEARCH_SECONDS = 70.0                     # to search a zone on the way
FOUND_PER_SEARCH = (1, 3)                 # parts of one stock found by a search
UNITS_PER_ITEM = 1.0                      # taken from the stock of the zone for each
FIGHT_SECONDS = (15.0, 60.0)              # fight, hide or wait
SUBSTATION = {"zone": "Zone.Technical.Substation", "steps": [["relay"]], "seconds": 20.0}

# name: (seconds before leaving, speed, share of the free time spent searching for parts, searches on the way if parts miss)
PLAYERS = {
    "equilibre": (40.0, 1.0, 0.4, True),
    "prudent": (90.0, 0.7, 0.5, True),
    "presse": (15.0, 1.2, 0.0, False),
    "debutant": (180.0, 0.6, 0.2, True),
    "absent": (None, 1.0, 0.0, False),    # never leaves the control room
}


def zone_cost(zone):
    return ZONES[zone][4] if zone in ZONES else OTHER_COSTS[zone]


def zone_danger(zone):
    return ZONES[zone][5] if zone in ZONES else OTHER_DANGER[zone]


def mission_of(node):
    return MISSIONS.get(node["mission"], SUBSTATION)


class Node:
    def __init__(self, row):
        self.row, self.state, self.outcome = row, "locked", None
        self.since, self.opened, self.last_chance = 0.0, 0, None
        self.relapse, self.makeshift = None, False


class Game:
    def __init__(self, seed, player):
        self.rng, self.now, self.player = random.Random(seed), 0.0, PLAYERS[player]
        self.nodes = {row["id"]: Node(row) for row in NODES}
        self.next_open, self.losses, self.log = PACE["FirstDelaySeconds"], 0, []
        self.stock = {z: {line[0]: float(line[1]) for line in row[7]} for z, row in ZONES.items()}
        self.known = {z for z, row in ZONES.items() if row[6]} | set(OTHER_COSTS)
        self.bag = {k: 0 for k in PARTS}
        self.bag["Scrap"] = self.bag["Tape"] = 1
        self.job, self.free_at, self.ended = None, 0.0, []
        self.open_seconds = self.quiet = self.longest_quiet = 0.0

    def note(self, what, name):
        self.log.append((self.now, what, name))

    # ---- Same rules as MissionCampaignSubsystem.cpp ---------------------------------------------
    def _links_met(self, node):
        return all(self.nodes[i].outcome and (o == "ANY" or o == self.nodes[i].outcome) for i, o in node.row["after"])

    def _is_aftermath(self, node):
        return any(o == "LOST" for _i, o in node.row["after"])

    def _aftermath_left(self, node):
        name = node.row["id"]
        return node.outcome == "LOST" and any([name, "LOST"] in o.row["after"] and not (o.state == "ended" and o.outcome == "SUCCEEDED")
                                              for o in self.nodes.values())

    def _window(self, node):
        share = max(PACE["MinWindowShare"], PACE["WindowFactorPerReturn"] ** max(0, node.opened - 1))
        return node.row["window"] * share

    def _open(self, node, why="open"):
        node.state, node.since = "open", self.now
        node.opened += 1
        node.relapse, node.makeshift, node.last_chance = None, False, None
        self.next_open = self.now + max(PACE["MinIntervalSeconds"], PACE["IntervalSeconds"] * PACE["IntervalFactorPerLoss"] ** self.losses)
        self.note(why, node.row["id"])
        self._effects(node.row["opened"])

    def _end(self, node, outcome):
        node.state, node.outcome, node.since = "ended", outcome, self.now
        node.relapse = self.now + self.rng.uniform(*PACE["MakeshiftHoldSeconds"]) if outcome == "SUCCEEDED" and node.makeshift else None
        self.next_open = min(self.next_open, self.now + self.rng.uniform(*PACE["BreathSeconds"]))
        self.next_open = max(self.next_open, self.now + PACE["AftermathSeconds"])
        self.note("lost" if outcome == "LOST" else "patched" if node.makeshift else "fixed", node.row["id"])
        self.ended.append((node.row["id"], outcome, node.makeshift))
        self._effects(node.row["lost" if outcome == "LOST" else "succeeded"])

    def _lose(self, node):
        self.losses += 1
        self._end(node, "LOST")
        for other in self.nodes.values():
            if [node.row["id"], "LOST"] in other.row["after"] and other.state != "open" and self._links_met(other):
                other.state, other.since = "waiting", self.now
                self.next_open = min(self.next_open, self.now + PACE["AftermathSeconds"])
        # Its incident is still there: the mission comes straight back (substation B).
        if not any(e[0] == "end" for e in node.row["lost"]):
            self._open(node, "still there")

    def _tick(self):
        for node in self.nodes.values():
            if node.state == "open":
                left = node.last_chance - self.now if node.last_chance else self._window(node) - (self.now - node.since)
                if node.row["window"] and not node.done and left <= 0:
                    if self.job and self.job["node"] is node and not node.last_chance:
                        node.last_chance = self.now + PACE["LastChanceSeconds"]
                        self.note("last chance", node.row["id"])
                    else:
                        self._lose(node)
            elif node.state == "locked":
                if self._links_met(node):
                    node.state, node.since = "waiting", self.now
            elif node.state == "ended":
                if node.relapse is not None and self.now >= node.relapse:
                    self._open(node, "relapse")
                elif node.relapse is None and node.row["repeat"] and self.now - node.since >= node.row["repeat"] and not self._aftermath_left(node):
                    if not self._is_aftermath(node) or node.outcome == "LOST":
                        node.state, node.since = "waiting", self.now
        if self.now >= self.next_open and sum(n.state == "open" for n in self.nodes.values()) < PACE["MaxOpen"]:
            ready = [n for n in self.nodes.values() if n.state == "waiting" and self.now - n.since >= n.row["delay"]]
            if ready:
                self._open(min(ready, key=lambda n: (not self._is_aftermath(n), min(n.opened, 99), n.row["depth"])))

    def _effects(self, rows):
        for row in rows:
            if row[0] == "danger" and row[3]:
                self.known.add(row[1])
            elif row[0] == "stock":
                for zone, lines in self.stock.items():
                    for resource in lines:
                        if (zone + ".").startswith(row[1] + ".") and (resource + ".").startswith(row[2] + "."):
                            lines[resource] = max(0.0, lines[resource] * (1.0 - row[3]) + row[4])

    # ---- The player ------------------------------------------------------------------------------
    def _search(self, zone, resource, wanted):
        """Looks for parts of one stock in a zone; returns the seconds spent."""
        if self.stock.get(zone, {}).get(resource, 0.0) < 1.0:
            return 0.0
        found = min(self.rng.randint(*FOUND_PER_SEARCH), int(self.stock[zone][resource] / UNITS_PER_ITEM))
        self.stock[zone][resource] -= found * UNITS_PER_ITEM
        same = [k for k in wanted if PARTS[k][1] == resource] or [k for k in PARTS if PARTS[k][1] == resource]
        for _ in range(found):
            self.bag[self.rng.choice(same) if self.rng.random() < 0.7 else self.rng.choice([k for k in PARTS if PARTS[k][1] == resource])] += 1
        return SEARCH_SECONDS / self.player[1]

    def _nearest(self, resource):
        zones = [z for z in self.stock if z in self.known and self.stock[z].get(resource, 0.0) >= 1.0]
        return min(zones, key=zone_cost) if zones else None

    def _walk(self, cost):
        return cost * WALK_PER_COST / self.player[1]

    def _fights(self, zone):
        return sum(self.rng.uniform(*FIGHT_SECONDS) for _ in range(2) if self.rng.random() < zone_danger(zone)) / self.player[1]

    def _take_job(self):
        delay, speed, free, detour = self.player
        waiting = [n for n in self.nodes.values() if n.state == "open" and not n.done]
        if delay is None:
            return
        if not waiting:
            if free and self.rng.random() < free / 6.0:   # goes out for parts
                resource = min(("Resource.Parts", "Resource.Tools", "Resource.Power"), key=lambda r: sum(self.bag[k] for k in PARTS if PARTS[k][1] == r))
                zone = self._nearest(resource)
                if zone:
                    self.free_at = self.now + 2 * self._walk(zone_cost(zone)) + self._search(zone, resource, []) + self._fights(zone)
            return
        node = min(waiting, key=lambda n: (self._window(n) or 1e9) - (self.now - n.since))
        mission = mission_of(node.row)
        zone, objectives = mission["zone"], [o for s in mission["steps"] for o in s]
        need = {}
        for objective in objectives:
            for key, count in REPAIRS.get(objective, {}).get("parts", ()):
                need[key] = need.get(key, 0) + count
        seconds = delay * self.rng.uniform(0.5, 1.5)
        if detour:
            for resource in sorted({PARTS[k][1] for k in need}):
                for _try in range(2):
                    missing = [k for k in need if PARTS[k][1] == resource and self.bag[k] < need[k]]
                    where = self._nearest(resource)
                    if missing and where:
                        extra = max(0.0, zone_cost(where) - zone_cost(zone) * 0.5)   # half of it is on the way
                        seconds += self._walk(extra) + self._search(where, resource, missing)
        seconds += self._walk(zone_cost(zone)) + self._fights(zone)
        makeshift = False
        for objective in objectives:
            repair = REPAIRS.get(objective)
            work = repair["seconds"] if repair else SUBSTATION["seconds"]
            for key, count in (repair or {}).get("parts", ()):
                if self.bag[key] < count:
                    makeshift, work = True, repair["seconds"] * repair["makeshift"]
            if repair and work == repair["seconds"]:
                for key, count in repair["parts"]:
                    self.bag[key] -= count
            if repair and repair.get("hold") and self.rng.random() < 0.25 / speed:
                work += 40.0   # one of them slipped: again
            seconds += work + BETWEEN_POINTS / speed
        self.job = {"node": node, "done": self.now + seconds, "back": self._walk(zone_cost(zone)), "makeshift": makeshift, "opened": node.opened}

    def _play(self):
        if self.job:
            node = self.job["node"]
            if node.state != "open" or node.opened != self.job["opened"]:
                self.job, self.free_at = None, self.now + 60.0   # too late: walks back
            elif self.now >= self.job["done"]:
                node.done, node.makeshift = True, self.job["makeshift"]
                if self.now >= self.job["done"] + self.job["back"]:
                    self._end(node, "SUCCEEDED")
                    self.job, self.free_at = None, self.now + 30.0
        elif self.now >= self.free_at:
            self._take_job()

    def run(self, seconds):
        for node in self.nodes.values():
            node.done = False
        while self.now < seconds:
            before = {n: n.opened for n in self.nodes.values()}
            self._tick()
            for node, opened in before.items():
                if node.opened != opened:
                    node.done = False
            self._play()
            is_open = any(n.state == "open" for n in self.nodes.values())
            self.open_seconds += is_open
            self.quiet = 0.0 if is_open else self.quiet + 1.0
            self.longest_quiet = max(self.longest_quiet, self.quiet)
            self.now += 1.0
        return self


def _play_one(job):
    seed, name, seconds = job
    return Game(seed, name).run(seconds)


def check_tables():
    """What must be true whatever the player does."""
    problems = []
    ids = {n["id"] for n in NODES}
    incidents = {i["asset"]: i["tag"] for name in ("incidents_content.py", SCRIPT) for i in script_table(name, "INCIDENTS")}
    for mission in MISSIONS.values():
        for objective in (o for step in mission["steps"] for o in step):
            if objective not in REPAIRS:
                problems.append("%s: no repair for %s" % (mission["asset"], objective))
        for step in mission["steps"]:   # points of a group must open together
            groups = {tuple(REPAIRS[o].get("hold", ())) for o in step}
            if len(groups) > 1:
                problems.append("%s: a step mixes points to hold with others" % mission["asset"])
    for repair in REPAIRS.values():
        if repair["parts"] and "hold" in repair:
            problems.append("%s: parts would be spent again at every slip" % repair["asset"])
        if "hold" in repair:
            group = [r for r in REPAIRS.values() if r.get("hold") == repair["hold"]]
            slow = sum(r["seconds"] + BETWEEN_POINTS / 0.6 for r in group) - group[0]["seconds"] - BETWEEN_POINTS / 0.6
            if slow > repair["hold"][1] + 12.0:
                problems.append("%s: a slow player needs %.0f s, it holds %.0f s" % (repair["asset"], slow, repair["hold"][1]))
    for node in NODES:
        mission = mission_of(node)
        for other, _outcome in node["after"]:
            if other not in ids:
                problems.append("%s waits for %s, which does not exist" % (node["id"], other))
        if node["mission"] not in MISSIONS:
            continue
        started = [incidents[e[1]] for e in node["opened"] if e[0] == "incident"]
        if mission["incident"] not in started:
            problems.append("%s: opening it does not start %s" % (node["id"], mission["incident"]))
        if not any(e[0] == "end" and e[1] == mission["incident"] and e[2] == mission["zone"] for e in node["lost"]):
            problems.append("%s: once lost, its incident stays and brings the mission back" % node["id"])
        # Bare minimum for a slow player who patches everything up, with the shortest window.
        work = sum(REPAIRS[o]["seconds"] * REPAIRS[o].get("makeshift", 1.0) + BETWEEN_POINTS / 0.6 for s in mission["steps"] for o in s)
        least = zone_cost(mission["zone"]) * WALK_PER_COST / 0.6 + work
        shortest = node["window"] * PACE["MinWindowShare"]
        if node["window"] and least > shortest * 0.85:
            problems.append("%s: %.0f s at the very least for a window of %.0f s" % (node["id"], least, shortest))
    return problems


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--hours", type=float, default=3.0)
    parser.add_argument("--seeds", type=int, default=60)
    parser.add_argument("--trace", type=int)
    parser.add_argument("--player", choices=sorted(PLAYERS), default="equilibre")
    parser.add_argument("--check", action="store_true")
    options = parser.parse_args()
    seconds = options.hours * 3600.0

    if options.trace is not None:
        for at, what, name in Game(options.trace, options.player).run(seconds).log:
            print("%5.1f min  %-12s %s" % (at / 60.0, what, name))
        return 0

    problems = check_tables()
    print("%-10s %8s %8s %8s %8s %8s %9s %9s" % ("player", "problems", "fixed", "patched", "lost", "open", "quiet max", "all seen"))
    with Pool() as pool:
        jobs = [(seed, name, seconds) for name in PLAYERS for seed in range(options.seeds)]
        played = pool.map(_play_one, jobs, chunksize=5)
    for rank, name in enumerate(PLAYERS):
        games = played[rank * options.seeds:(rank + 1) * options.seeds]
        ends = [e for g in games for e in g.ended]
        mean = lambda f: statistics.mean(f(g) for g in games)
        lost = sum(o == "LOST" for _n, o, _m in ends) / max(1, len(ends))
        seen = mean(lambda g: all(n.opened for n in g.nodes.values() if not g._is_aftermath(n)))
        quiet = statistics.quantiles([g.longest_quiet for g in games], n=10)[8]
        print("%-10s %8.1f %7.0f%% %7.0f%% %7.0f%% %7.0f%% %7.1f m %8.0f%%" % (
            name, mean(lambda g: sum(n.opened for n in g.nodes.values())),
            100 * sum(o == "SUCCEEDED" and not m for _n, o, m in ends) / max(1, len(ends)),
            100 * sum(o == "SUCCEEDED" and m for _n, o, m in ends) / max(1, len(ends)), 100 * lost,
            100 * mean(lambda g: g.open_seconds) / seconds, quiet / 60.0, 100 * seen))
        # Nine games out of ten never stay longer without a campaign problem (the first comes after ten minutes,
        # and the random incidents, not played here, fill part of it).
        if quiet > 15 * 60.0:
            problems.append("%s: %.0f minutes without any problem" % (name, quiet / 60.0))
        # Losing must happen to a beginner without becoming the rule, and stay rare for a good player.
        low, high = {"debutant": (0.05, 0.4), "equilibre": (0.0, 0.2)}.get(name, (0.0, 1.0))
        if not low <= lost <= high:
            problems.append("%s: %.0f %% of the problems lost (%.0f to %.0f wanted)" % (name, 100 * lost, 100 * low, 100 * high))
        if name != "absent" and seen < 0.9:
            problems.append("%s: only %.0f %% of the games reach the auxiliary engine" % (name, 100 * seen))
    for problem in problems:
        print("! " + problem)
    print("%d problem(s)" % len(problems))
    return 1 if options.check and problems else 0


if __name__ == "__main__":
    sys.exit(main())
