"""Rules of the campaign of repair missions, shared by campaign_sim.py and ship_sim.py.

Copied from MissionCampaignSubsystem.cpp (_tick, _open, _end, _lose, _adopt): change both together.
The tables come from Content/Python/campaign_content.py.
"""
from game_data import script_table

SCRIPT = "campaign_content.py"
NODES = script_table(SCRIPT, "NODES")
PACE = script_table(SCRIPT, "PACE")
PARTS = script_table(SCRIPT, "PARTS")
# script_table gives lists, never tuples.
MISSIONS = {m["asset"]: m for m in script_table(SCRIPT, "MISSIONS")}
REPAIRS = {r["tag"]: r for r in script_table(SCRIPT, "REPAIRS")}

# Built by missions_content.py, outside any table.
SUBSTATION = {"zone": "Zone.Technical.Substation", "steps": [["relay"]], "seconds": 20.0, "incident": "Incident.Power"}
OTHER_COSTS = {"Zone.Quarter.Tech": 4, "Zone.Engine": 14}   # no Zone Definition
OTHER_DANGER = {"Zone.Quarter.Tech": 0.3, "Zone.Engine": 0.7}


def mission_of(row):
    return MISSIONS.get(row["mission"], SUBSTATION)


class Node:
    def __init__(self, row):
        self.row, self.state, self.outcome = row, "locked", None
        self.since, self.opened, self.last_chance = 0.0, 0, None
        self.relapse, self.makeshift = None, False
        self.done = False    # objectives done, on the way back


class Campaign:
    """The owner sets `now`, says who is on the way (_on_the_way) and what the effects do (_effects)."""

    def __init__(self, rng):
        self.rng, self.now = rng, 0.0
        self.nodes = {row["id"]: Node(row) for row in NODES}
        self.next_open, self.losses = PACE["FirstDelaySeconds"], 0
        self.ended = []

    # ---- to override -----------------------------------------------------------------------------
    def note(self, what, name):
        pass

    def _effects(self, rows):
        raise NotImplementedError

    def _on_the_way(self, node):
        raise NotImplementedError

    # ---- reading ---------------------------------------------------------------------------------
    def open_nodes(self):
        return [n for n in self.nodes.values() if n.state == "open"]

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

    def time_left(self, node):
        return node.last_chance - self.now if node.last_chance else self._window(node) - (self.now - node.since)

    # ---- changes ---------------------------------------------------------------------------------
    def _open(self, node, why="open", effects=True):
        node.state, node.since = "open", self.now
        node.opened += 1
        node.relapse, node.makeshift, node.last_chance, node.done = None, False, None, False
        self.next_open = self.now + max(PACE["MinIntervalSeconds"], PACE["IntervalSeconds"] * PACE["IntervalFactorPerLoss"] ** self.losses)
        self.note(why, node.row["id"])
        if effects:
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
                if node.row["window"] and not node.done and self.time_left(node) <= 0:
                    if not node.last_chance and self._on_the_way(node):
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
        if self.now >= self.next_open and len(self.open_nodes()) < PACE["MaxOpen"]:
            ready = [n for n in self.nodes.values() if n.state == "waiting" and self.now - n.since >= n.row["delay"]]
            if ready:
                self._open(min(ready, key=lambda n: (not self._is_aftermath(n), min(n.opened, 99), n.row["depth"])))
