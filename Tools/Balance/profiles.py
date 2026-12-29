"""How a person plays. THIS FILE IS A SET OF ASSUMPTIONS: nobody has played a whole game yet.

A profile looks at the Dispatch board every so often, picks teams its own way, and goes out in first
person for the rest of the time. Replace the numbers with measured ones after the first play tests.
"""
import math
from collections import Counter

from campaign_rules import PARTS, REPAIRS, SUBSTATION, mission_of
from farm import PICKING, STARTING, TENDING
from first_person import Weapon, meet_creature, open_container, patch_up
from ship_sim import poisson, under

# First person, all assumptions: seconds and chances per outing. Aim, dodging and containers: first_person.py.
WALK_SECONDS_PER_COST = 9.0    # one way, on foot, per point of a zone's travel cost
QUARTER_COST = 3               # the crew quarters have no Dispatch travel cost: next door
OTHER_COSTS = {"Zone.Quarter.Tech": 4, "Zone.Engine": 14}
REPAIR_SECONDS = (60.0, 150.0) # any other problem: find it, fix it
SICK_DECAY, SICK_HOURS = 2.5, 5.0   # SpoiledFoodEffect.h
BETWEEN_POINTS = 12.0          # between two repair points of a mission
CONTAINERS_SEARCHED = (3, 7)   # by someone who came for that
CONTAINERS_ON_THE_WAY = (0, 2)
CONTAINER_SECONDS = 20.0       # find it, open it, sort it out
FIGHTS_PER_DANGER = 1.8        # average number of creatures met in a zone of danger 1
HURT = 55.0                    # health under which a medkit is used
CARE_BELOW = 60.0              # health under which someone goes to the automatic pharmacy before anything else
CARE_ENOUGH = 80.0             # and until which they stay there
WOUNDED = 45.0                 # under this nobody leaves for a mission, as long as something can still heal them
BARELY_ALIVE = 25.0            # under this nobody does: nothing heals by itself, they look for medkits instead
CARE_SECONDS = 8.0             # analysis, injection
STARTING_RATIONS = 2
FARM_TASKS = {"start": 20.0, "bed": 4.0, "pour": 3.0}   # seconds by hand in the greenhouse
KEPT_RATIONS = 3               # the rest goes to the crew's stores (Dispatch terminal)
APEX_SECONDS = (60.0, 180.0)   # an outing that meets La Veilleuse: waiting in the dark, going round her
APEX_CAUGHT = 0.5              # chance that she touches the player, for a skill of 0.5
APEX_DAMAGE = 45.0             # attack of DA_Creature_Veilleuse
APEX_DRIVEN_OFF = 0.35         # power cut or enough bullets, when she did not touch anyone
BODY_SECONDS = 25.0            # search a body, lift it
RELAY_SECONDS = 15.0           # black screen, look around, leave again

HEIR_WORTH = {"WorkSpeed": 0.5, "Aim": 0.3, "DamageTaken": -0.3}   # what someone who thinks about it looks for in the next one

SHORTCUT_SEEN = 0.35           # chance to come across one that opens from the zone the player is in
SHORTCUT_TOLD = 0.8            # the same, when a team had pointed it out
SHORTCUT_SECONDS = (20.0, 60.0)

BELONGINGS = ("weapons", "ammo", "bag", "rations", "medkits", "snacks")


class Player:
    def __init__(self):
        self.crew_id = "Officer"
        self.busy_until, self.task, self.trip, self.node = 0.0, None, None, None
        self.next_look, self.next_meal = 0.0, 0.0
        self.jams, self.fired = 0, 0
        self.met_apex, self.carried = False, None
        self.sick_until = 0.0
        self.new_pockets(STARTING_RATIONS)
        self.hunger, self.health = 100.0, 100.0

    def new_pockets(self, rations=0):
        self.weapons, self.ammo, self.bag, self.rations, self.medkits = [], Counter(), Counter(), rations, 0
        self.snacks = Counter()   # every food but the ration


class Down(Exception):
    """The player went down in the middle of a trip."""


class Profile:
    """look: seconds between two looks at the board; outside: share of free time spent out in first person;
    min_chance: least success accepted; rest_at: stress that sends someone to bed (2 = never);
    care: shares meals, brings bodies home; best_team: picks the best people, else whoever is free; skill: first
    person skill; prep: seconds before leaving for a repair mission; speed: on foot; delegates: lets a team
    try first when the Dispatch knows how."""

    def __init__(self, name, look, outside, min_chance, rest_at, care, best_team, skill, max_out=3, board=True,
                 prep=40.0, speed=1.0, delegates=False):
        self.name, self.look, self.outside, self.min_chance = name, look, outside, min_chance
        self.rest_at, self.care, self.best_team, self.skill = rest_at, care, best_team, skill
        self.max_out, self.board = max_out, board
        self.prep, self.speed, self.delegates = prep, speed, delegates

    def start(self, _ship):
        return Player()

    def zone_of(self, ship, p):
        """Where the player is, for the systems that look for them. None on the control deck."""
        return p.task[1] if p.task and ship.elapsed < p.busy_until else None

    def meet_apex(self, ship, p):
        zone, apex = self.zone_of(ship, p), ship.apex
        if not zone or p.met_apex or not apex.zone or not (under(zone, apex.zone) or under(apex.zone, zone)):
            return
        p.met_apex = True
        rng = ship.rng
        ship.note("apex_met", zone)
        p.busy_until += rng.uniform(*APEX_SECONDS)
        if rng.random() < APEX_CAUGHT * (1.5 - self.skill):
            ship.stats["apex_caught"] += 1
            p.health -= APEX_DAMAGE * self.stat(ship, p, "DamageTaken")
            ship.apex_leaves("fed")
            if p.health <= 0:
                self.go_down(ship, p, "apex")
        elif rng.random() < APEX_DRIVEN_OFF:
            ship.apex_leaves(rng.choice(("starved", "repelled")))
        else:
            ship.apex_leaves("fed")   # on the lamps around

    def play(self, ship, p):
        self.live_body(ship, p)
        self.meet_apex(ship, p)
        if ship.elapsed < p.busy_until:
            return
        if p.trip:
            try:
                p.busy_until = ship.elapsed + next(p.trip)
            except StopIteration:
                p.trip = p.task = p.node = None
            except Down:
                self.go_down(ship, p, "fight")
            return
        if ship.elapsed >= p.next_look:
            p.next_look = ship.elapsed + self.look
            if self.board:
                self.look_at_board(ship, p)
            if self.board:
                self.take_medkits(ship, p)
            if self.board and p.health < CARE_BELOW and self.can_be_treated(ship):
                self.leave(ship, p, "care", ship.d.care["zone"])
            elif self.board and p.hunger < 35.0 and not p.rations:
                self.go_out(ship, p, hungry=True)
            elif self.board and self.take_mission(ship, p):
                return
            elif ship.rng.random() < self.outside * self.look / 120.0:
                self.go_out(ship, p)

    def stat(self, ship, p, name):
        """CrewTalentsSubsystem::GetPawnStat: the talents of whoever the player is, here."""
        value = ship.talents.stat(p.crew_id, name, ship.where(p.task[1]) if p.task else frozenset())
        agent = ship.agents.get(p.crew_id)
        if agent and name in ("WorkSpeed", "Aim", "ReloadSpeed") and ship.d.talent_members:
            s = ship.d.talent_settings
            value *= (1 - s.FatigueLoss01 * agent.fatigue) * (1 - s.StressLoss01 * agent.stress)
        return value

    # ---- body --------------------------------------------------------------------------------
    def live_body(self, ship, p):
        sick = SICK_DECAY if ship.clock < p.sick_until else 1.0
        p.hunger = max(0.0, p.hunger - sick * ship.d.hunger_per_hour * 5.0 / ship.hour)
        snack = next((k for k in ("Vegetables", "EnergyBar", "LuxuryCan") if p.snacks[k]), None)
        if p.hunger < 45.0 and snack:
            p.snacks[snack] -= 1
            p.hunger = min(100.0, p.hunger + ship.d.meals[snack])
            ship.stats["player_snacks"] += 1
        if p.hunger < 45.0 and p.rations > 0:
            p.rations -= 1
            p.hunger = min(100.0, p.hunger + ship.d.ration_hunger)
            ship.stats["player_rations"] += 1
        if p.hunger < 5.0 and p.snacks["SpoiledRation"]:   # nothing else
            p.snacks["SpoiledRation"] -= 1
            p.hunger += ship.d.meals["SpoiledRation"]
            p.sick_until = ship.clock + SICK_HOURS * ship.hour
            ship.stats["player_spoiled"] += 1
        if p.hunger <= 0:
            ship.stats["player_starving_s"] += 5
            p.health += ship.d.starving_per_hour * 5.0 / ship.hour
            if p.health <= 0:
                self.go_down(ship, p, "hunger")
        if p.health < HURT and p.medkits:
            p.medkits -= 1
            p.health = min(100.0, p.health + ship.d.medkit_health * self.stat(ship, p, "Healing"))
            ship.stats["medkits_used"] += 1

    def can_be_treated(self, ship):
        care = ship.d.care
        return (ship.zone_stock[care["zone"]].get("Resource.Medical", 0.0) >= care["cost"]
                and (care["uses"] < 0 or ship.stats["treatments"] < care["uses"]))

    def take_medkits(self, ship, p):
        """The crate of medkits of the control room (Dispatch Supply Locker): what the teams brought back."""
        while p.health + ship.d.medkit_health * p.medkits < CARE_BELOW and ship.stock["Resource.Medical"] >= ship.d.medkit_units:
            ship.stock["Resource.Medical"] -= ship.d.medkit_units
            p.medkits += 1
            ship.stats["medkits_taken"] += 1

    def treatment(self, ship, p):
        """At the automatic pharmacy: a while between two injections."""
        while p.health < CARE_ENOUGH and self.can_be_treated(ship):
            yield CARE_SECONDS
            ship.take(ship.zone_stock[ship.d.care["zone"]], "Resource.Medical", ship.d.care["cost"])
            p.health = min(100.0, p.health + ship.d.care["health"] * self.stat(ship, p, "Healing"))
            ship.stats["treatments"] += 1
            if p.health < CARE_ENOUGH:
                yield ship.d.care["cooldown"]

    def go_down(self, ship, p, why):
        """During a mission someone else takes over; otherwise hours are lost at the infirmary."""
        ship.note("player_down", why)
        task, node = p.task, p.node
        p.trip = p.task = p.node = None
        p.met_apex = False
        if p.carried in ship.bodies:
            p.carried["zone"] = task[1]
        p.carried = None
        def worth(agent):   # the screen shows what each one is good at
            here = ship.where(task[1])
            return sum(w * (ship.talents.stat(agent.id, name, here) - 1) for name, w in HEIR_WORTH.items()) if self.best_team else 0.0
        heir = ship.next_member(worth) if ship.d.relay_on and node else None
        if not heir:
            p.health = ship.d.wake_health
            ship.faint(ship.d.hours_lost)
            p.busy_until = ship.elapsed
            return
        ship.player_fell(p.crew_id, task[1], {name: getattr(p, name) for name in BELONGINGS})
        ship.note("relay", "%s -> %s" % (p.crew_id, heir.id))
        heir.status = "Field"
        p.crew_id, p.hunger, p.health = heir.id, 100.0, 100.0 * max(ship.d.relay_min_health, heir.health)
        p.new_pockets()
        p.busy_until = ship.elapsed + RELAY_SECONDS
        if node.state == "open":
            self.leave(ship, p, "mission", task[1], node)

    # ---- board -------------------------------------------------------------------------------
    def look_at_board(self, ship, p):
        for a in ship.agents.values():
            if a.status == "Available" and a.stress >= self.rest_at:
                ship.rest(a)
        self.hand_out_gear(ship)
        if self.best_team and ship.pantry:   # portions, on the terminal of the control room
            days = ship.food() / max(1, ship.mouths())
            ship.pantry.portion = ship.d.provisions.ReducedPortion if days < (2.0 if self.care else 1.0) else 1.0
        if self.care and ship.elapsed >= p.next_meal and ship.food() > 4 * ship.mouths():
            home = [a for a in ship.agents.values() if a.aboard]
            if len(home) >= 2 and max(a.stress for a in home) > 0.3:
                ship.take(ship.stock, "Resource.Food", ship.d.meal_ration * (len(home) + 1))
                for a in home:
                    ship.add_stress(a, -0.1)
                p.next_meal = ship.elapsed + 4 * ship.hour
                ship.stats["meals"] += 1
        if self.best_team and ship.supply_low() and not any("haul" in ship.d.missions[x["name"]] and
                ship.d.missions[x["name"]]["haul"] == "Resource.Food" for x in ship.offers + ship.missions):
            ship.make_offer("DA_DM_Vivres", requested=True)
        for offer in sorted(ship.offers, key=lambda o: -self.interest(ship, o)):
            if len(ship.missions) >= self.max_out:
                break
            team = self.pick_team(ship, offer)
            # A problem that keeps growing is worth a worse bet than a supply run.
            wanted = self.min_chance - (0.12 if ship.d.missions[offer["name"]].get("script") else 0.0)
            if team and ship.chance(offer["name"], offer, team) >= wanted:
                ship.launch(offer, team)

    def hand_out_gear(self, ship):
        for a in ship.agents.values():
            if a.status == "Available":
                while len(a.gear) < 2 and ship.armory:
                    a.gear.append(ship.armory.pop(0))

    def interest(self, ship, offer):
        m = ship.d.missions[offer["name"]]
        if not self.best_team:
            return ship.rng.random()
        if offer["name"] in (STARTING, TENDING, PICKING):   # tomorrow's meals, before a problem that can wait
            return 3.5 if ship.food() < 4 * ship.mouths() else 2.5
        if m.get("script"):
            return 3.0
        if m.get("haul") == "Resource.Food":
            return 4.0 if ship.supply_low() else 2.0 if ship.food() < 5 * ship.mouths() else 0.5
        if m.get("haul") == "Resource.Medical":
            return 2.5 if ship.stock["Resource.Medical"] < 2 else 0.4
        if m.get("survivors"):
            return 3.5 if any(a.status in ("Missing", "NotRecruited") for a in ship.agents.values()) else 0.1
        return 1.5

    def pick_team(self, ship, offer):
        free = [a for a in ship.agents.values() if ship.can_go(a)]
        low, high = ship.d.missions[offer["name"]]["agents"]
        if len(free) < low:
            return None
        if not self.best_team:
            return ship.rng.sample(free, ship.rng.randint(low, min(high, len(free))))
        free.sort(key=lambda a: -ship.chance(offer["name"], offer, [a]))
        team = free[:low]
        while len(team) < min(high, len(free)) and ship.chance(offer["name"], offer, team) < 0.8:
            team = free[:len(team) + 1]
        return team

    # ---- first person ------------------------------------------------------------------------
    def take_mission(self, ship, p):
        """The repair missions of the campaign, on the dashboard of the control room."""
        if not ship.campaign or p.health < (WOUNDED if self.can_be_treated(ship) else BARELY_ALIVE):
            return False
        waiting = [n for n in ship.campaign.open_nodes() if not n.done and not ship.campaign._team_on(n)]
        if self.delegates:   # a team first, as long as one may still leave and there is time left
            waiting = [n for n in waiting if ship.campaign.time_left(n) < 0.6 * n.row["window"]
                       or not any(ship.repair_of(i) for i in ship.campaign.problems(n))]
        if not waiting or ship.rng.random() > max(0.35, min(1.0, 2.0 * self.outside)):
            return False
        node = min(waiting, key=ship.campaign.time_left)
        self.leave(ship, p, "mission", mission_of(node.row)["zone"], node)
        return True

    def go_out(self, ship, p, hungry=False):
        preserved = [z for z in sorted(ship.known) if ship.zone_stock[z].get("Resource.Food.Preserved", 0.0) >= 1.0] if hungry else []
        if hungry and preserved:
            self.leave(ship, p, "eat", min(preserved, key=lambda z: ship.d.zones[z]["travel"]))
            return
        if hungry:   # nothing left within reach: from the crew's stores
            p.rations += int(ship.take(ship.stock, "Resource.Food", 1.0))
            return
        targets = [(2.0 + 2.0 * i.severity, "repair", i.zone) for i in ship.incidents
                   if i.tag not in ("Incident.Ventilation", "Incident.Cooling", "Incident.Water", "Incident.Smoke", "Incident.Propulsion")]
        rounds = sum(p.ammo.values()) + sum(w.loaded for w in p.weapons)
        targets += [(1.5 + n.pressure, "nest", n.zone) for n in ship.nests if n.known and n.growth >= 0.2 and p.weapons]
        targets += [(3.0 * ship.level[z], "heart", z) for z in ship.hearts.values() if ship.level[z] > 0.35]
        if self.care:
            targets += [(6.0, "body", b["zone"]) for b in ship.bodies]
        targets += [(0.8, "scout", z) for z in sorted(set(ship.d.zones) - ship.known)]
        for zone, farm in ship.farms.items():
            if zone not in ship.known:
                continue
            if not farm.running:
                if farm.powered():
                    targets.append((3.0 if self.best_team else 1.0, "farm", zone))
            elif farm.ripe_units() >= 2 or farm.needs_hands():
                targets.append(((1.0 + 0.3 * farm.ripe_units() + farm.needs_hands()) * (2.0 if ship.supply_low() else 1.0), "farm", zone))
        need = (3.0 if p.health < WOUNDED and not p.medkits else 0.0) + (2.0 if p.hunger + 30 * p.rations < 60 else 0.0) + (1.5 if not p.weapons or rounds < 8 else 0.0) + 1.0
        lootable = sorted(z for z in ship.known if sum(ship.zone_stock[z].values()) >= 1)
        if lootable:
            targets.append((need, "loot", ship.rng.choice(lootable)))
        if not targets:
            return
        weights = [t[0] ** (2 if self.best_team else 1) for t in targets]
        self.leave(ship, p, *ship.rng.choices(targets, weights)[0][1:])

    def leave(self, ship, p, what, zone, node=None):
        gun = next((w for w in p.weapons if w.stats["ammo"] == "Pistol"), None)
        if gun and p.ammo["Pistol"] < 10:  # rounds the crew brought back, taken at the control room (Dispatch Supply Locker)
            p.ammo["Pistol"] += int(ship.take(ship.stock, "Resource.Ammo", 2.0) / ship.d.loot["Pistol"]["units"])
        for weapon in p.weapons:   # at the workbench
            cost = ship.d.patch["cost"]
            if weapon.condition < 0.5 and all(p.bag[k] >= n for k, n in cost):
                p.bag.subtract({k: n for k, n in cost})
                patch_up(ship.d, weapon)
                ship.stats["patches"] += 1
        p.task, p.node, p.met_apex = (what, zone), node, False
        p.trip = self.trip(ship, p, what, zone, node)
        ship.stats["outings"] += 1
        ship.stats["outing_" + what] += 1

    def walk(self, ship, zone):
        cost = ship.d.zones[zone]["travel"] if zone in ship.d.zones else OTHER_COSTS.get(zone, QUARTER_COST)
        return cost * ship.way_ratio(zone, crew=False) * WALK_SECONDS_PER_COST / self.speed

    def creatures(self, ship, p, zone):
        """Whatever waits there. Raises Down."""
        seconds = 0.0
        for _ in range(poisson(ship.rng, ship.danger(zone, apex=False) * FIGHTS_PER_DANGER)):
            fired = p.fired
            took, end, armed = meet_creature(ship.d, ship.rng, self.skill, p, lambda name: self.stat(ship, p, name))
            seconds += took
            ship.note("fight" if end != "hid" else "hid", zone)
            ship.stats["rounds_fired"] += p.fired - fired
            if armed:
                ship.stats["fights_" + armed] += 1
            p.weapons = [w for w in p.weapons if not w.broken] or p.weapons
            if end == "down":
                raise Down()
        return seconds

    def search(self, ship, p, zone, containers):
        for _ in range(ship.rng.randint(*containers)):
            for item, count in open_container(ship, zone):
                self.pick_up(ship, p, item, count)
            yield CONTAINER_SECONDS / self.speed

    def pick_up(self, ship, p, item, count):
        kind = ship.d.loot[item]["kind"]
        if item == "Ration":
            p.rations += count
        elif item in ship.d.meals:
            p.snacks[item] += count
        elif item == "Medkit":
            p.medkits += count
        elif kind == "ammo":
            p.ammo[item] += count
        elif kind == "weapon":
            ship.stats["weapons_found"] += 1
            p.weapons.append(Weapon(ship.d, item, ship.rng))
            if len(p.weapons) > 2:   # two at most: the worst one goes to the crew's armory, or to pieces
                worst = min(p.weapons, key=lambda w: w.power(p.ammo + Counter({w.stats["ammo"]: 6})))
                p.weapons.remove(worst)
                if worst.condition > 0.25:
                    ship.armory.append([worst.key, worst.condition])
                else:
                    p.bag.update({"Springs": 2, "Scrap": 1})
        elif kind == "crew_gear":
            ship.armory.append([item, 1.0])
        else:
            p.bag[item] += count

    def parts_missing(self, p, mission):
        need = Counter()
        for objective in (o for step in mission["steps"] for o in step):
            for key, count in REPAIRS.get(objective, {}).get("parts", ()):
                need[key] += count
        return {k: n - p.bag[k] for k, n in need.items() if p.bag[k] < n}

    def fetch_parts(self, ship, p, mission, zone):
        for _try in range(2):
            missing = self.parts_missing(p, mission)
            if not missing:
                return
            stock = PARTS[sorted(missing)[0]][1]
            zones = [z for z in sorted(ship.known) if ship.zone_stock[z].get(stock, 0.0) >= 1.0]
            if not zones:
                return
            where = min(zones, key=lambda z: ship.d.zones[z]["travel"])
            if where != zone:
                yield max(10.0, self.walk(ship, where) - 0.5 * self.walk(ship, zone))   # half of it is on the way
                yield self.creatures(ship, p, where) + 1.0
            yield from self.search(ship, p, where, CONTAINERS_SEARCHED)

    def work(self, ship, p, node, mission):
        """The points of a mission. Without the parts: longer, and it will not last."""
        for objective in (o for step in mission["steps"] for o in step):
            repair = REPAIRS.get(objective)
            seconds = repair["seconds"] if repair else SUBSTATION["seconds"]
            parts = dict((repair or {}).get("parts", ()))
            if any(p.bag[k] < n for k, n in parts.items()):
                node.makeshift = True
                seconds *= repair["makeshift"]
            else:
                p.bag.subtract(parts)
            if repair and repair.get("hold") and ship.rng.random() < 0.25 / self.speed:
                seconds += 40.0   # one of them slipped: again
            ship.stats["levels"] += ship.talents.add_xp(p.crew_id, ship.d.repair_xp)
            yield seconds / self.stat(ship, p, "WorkSpeed") + BETWEEN_POINTS / self.speed

    def trip(self, ship, p, what, zone, node):
        """A whole outing, as the seconds between two things that matter."""
        rng, mission = ship.rng, mission_of(node.row) if node else None
        opened = node.opened if node else 0
        if node:
            yield self.prep * rng.uniform(0.5, 1.5)
            if self.prep > 20.0:   # those in a hurry patch it up
                yield from self.fetch_parts(ship, p, mission, zone)
        yield self.walk(ship, zone)
        yield self.creatures(ship, p, zone) + 1.0
        for body in [b for b in ship.bodies if b["zone"] == zone][:1]:
            things = body["things"]
            p.weapons = sorted(p.weapons + things["weapons"], key=lambda w: -w.power(p.ammo + things["ammo"]))[:2]
            p.ammo += things["ammo"]
            p.bag += things["bag"]
            p.rations += things["rations"]
            p.snacks += things["snacks"]
            p.medkits += things["medkits"]
            things.update(weapons=[], ammo=Counter(), bag=Counter(), rations=0, medkits=0, snacks=Counter())
            yield BODY_SECONDS
        if node:
            if node.state == "open" and node.opened == opened and not node.done:
                yield from self.work(ship, p, node, mission)
            if node.state == "open" and node.opened == opened:
                node.done = True
                for i in ship.campaign.problems(node):
                    ship.resolve_incident(i, "player")
        elif what == "care":
            yield from self.treatment(ship, p)
        elif what == "farm":
            yield from self.garden(ship, p, zone)
        elif what not in ("loot", "eat", "scout", "body"):
            yield rng.uniform(*REPAIR_SECONDS) / (self.stat(ship, p, "WorkSpeed") if what == "repair" else 1.0)
            if rng.random() < self.skill:
                self.fix(ship, what, zone)
        if what == "scout":
            ship.known.add(zone)
            ship.note("zone_found", zone)
            for name, m in ship.d.missions.items():
                if m.get("discovers") == zone:
                    ship.done_once.add(name)
                    ship.offers = [o for o in ship.offers if o["name"] != name]
        yield from self.search(ship, p, zone, CONTAINERS_SEARCHED if what in ("loot", "eat", "scout") else CONTAINERS_ON_THE_WAY)
        if what == "eat" and not p.rations:   # someone hungry searches until there is something
            p.rations += int(ship.take(ship.zone_stock.get(zone, {}), "Resource.Food.Preserved", 1.0))
            yield 2 * CONTAINER_SECONDS
        yield self.open_shortcut(ship, zone)
        back = self.walk(ship, zone)
        body = next((b for b in ship.bodies if b["zone"] == zone), None)
        if body and (self.care or rng.random() < 0.5):
            p.carried, back = body, back / min(0.95, max(0.2, ship.d.carry_speed * self.stat(ship, p, "Carry")))
        yield back
        if p.carried:
            ship.body_saved(p.carried)
            p.carried = None
        if node and node.state == "open" and node.opened == opened:
            ship.campaign._end(node, "SUCCEEDED")
            ship.stats["missions_fps"] += 1
        extra = p.snacks["Vegetables"] - 2
        if extra > 0:
            p.snacks["Vegetables"] = 2
            ship.stock["Resource.Food.Fresh"] += extra
        for item, kept, stock in (("rations", KEPT_RATIONS, "Resource.Food.Preserved"), ("medkits", 2, "Resource.Medical")):
            extra = getattr(p, item) - kept
            if extra > 0:
                setattr(p, item, kept)
                ship.stock[stock] += extra

    def garden(self, ship, p, zone):
        farm = ship.farms[zone]
        if not farm.running and farm.powered():
            yield FARM_TASKS["start"]
            farm.start()
        if farm.running:
            yield FARM_TASKS["bed"] * (farm.count("dead") + farm.count("ripe")) + FARM_TASKS["pour"]
            p.snacks["SpoiledRation"] -= math.ceil(farm.tend(p.snacks["SpoiledRation"]))
            p.snacks["Vegetables"] += farm.harvest()

    def fix(self, ship, what, zone):
        if what == "repair":
            for i in [i for i in ship.incidents if i.zone == zone]:
                ship.resolve_incident(i, "player")
        elif what == "nest":
            for n in [n for n in ship.nests if n.zone == zone][:2]:
                ship.hurt_nest(n, 150.0)
        elif what == "heart":
            ship.kill_heart(zone)

    def open_shortcut(self, ship, zone):
        for tag in ship.shut_shortcuts(zone):
            if ship.rng.random() < (SHORTCUT_TOLD if tag in ship.spotted else SHORTCUT_SEEN):
                ship.open_shortcut(tag)
                return ship.rng.uniform(*SHORTCUT_SECONDS)
        return 1.0


PROFILES = [
    Profile("gestionnaire", look=20, outside=0.15, min_chance=0.55, rest_at=0.5, care=True, best_team=True, skill=0.7, prep=60, delegates=True),
    Profile("equilibre", look=45, outside=0.5, min_chance=0.5, rest_at=0.6, care=True, best_team=True, skill=0.75, prep=40),
    Profile("explorateur", look=90, outside=1.6, min_chance=0.4, rest_at=0.8, care=False, best_team=True, skill=0.85, max_out=2, prep=30, speed=1.1),
    Profile("prudent", look=30, outside=0.25, min_chance=0.7, rest_at=0.35, care=True, best_team=True, skill=0.6, max_out=2, prep=90, speed=0.7),
    Profile("temeraire", look=20, outside=0.8, min_chance=0.0, rest_at=2.0, care=False, best_team=False, skill=0.6, max_out=4, prep=15, speed=1.2),
    Profile("debutant", look=100, outside=0.4, min_chance=0.0, rest_at=2.0, care=False, best_team=False, skill=0.5, max_out=2, prep=180, speed=0.6),
    Profile("absent", look=60, outside=0.0, min_chance=2.0, rest_at=2.0, care=False, best_team=False, skill=0.0, board=False),
]
