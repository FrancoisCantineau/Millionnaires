"""How a person plays. THIS FILE IS A SET OF ASSUMPTIONS: nobody has played a whole game yet.

A profile looks at the Dispatch board every so often, picks teams its own way, and goes out in first
person for the rest of the time. Replace the numbers with measured ones after the first play tests.
"""
from ship_sim import poisson, under

# First person, all assumptions: seconds, rounds and chances per outing.
WALK_SECONDS_PER_COST = 9.0    # one way, on foot, per point of a zone's travel cost
QUARTER_COST = 3               # the crew quarters have no Dispatch travel cost: next door
REPAIR_SECONDS = (60.0, 150.0)
LOOT_SECONDS = (90.0, 210.0)
FIGHTS_PER_DANGER = 1.8        # average number of fights in a zone of danger 1
ROUNDS_PER_FIGHT = (4, 14)
DEATH_PER_FIGHT = 0.05         # with ammunition
MELEE_DEATH = 1.7              # times more with a crowbar only, or a broken gun
AMMO_UNITS_FOUND = (0, 3)      # Resource.Ammo units per looted zone, taken from its stock (the crew draws on it too)
ROUNDS_PER_UNIT = 5            # 9 mm rounds (weapons_content.py)
RATIONS_FOUND = (0, 3)         # per looted zone
RATION_FOOD = 30.0             # hunger given back by one ration (UHungerEffect)
STARTING_AMMO = 0              # nobody starts armed: weapons and rounds are found
STARTING_RATIONS = 2
APEX_SECONDS = (60.0, 180.0)   # an outing that meets La Veilleuse: waiting in the dark, going round her
APEX_CAUGHT = 0.5              # chance that she touches the player, for a skill of 0.5
APEX_DAMAGE = 45.0             # attack of DA_Creature_Veilleuse
APEX_DRIVEN_OFF = 0.35         # power cut or enough bullets, when she did not touch anyone
WEAPON_WEAR_PER_ROUND = 0.01   # 1 point of 100 per attack

SHORTCUT_SEEN = 0.35           # chance to come across one that opens from the zone the player is in
SHORTCUT_TOLD = 0.8            # the same, when a team had pointed it out
SHORTCUT_SECONDS = (20.0, 60.0)


class Player:
    def __init__(self):
        self.busy_until, self.task = 0.0, None
        self.next_look = 0.0
        self.hunger, self.rations, self.ammo, self.weapon = 100.0, STARTING_RATIONS, STARTING_AMMO, 1.0
        self.next_meal, self.torch = 0.0, 20.0
        self.health = 100.0
        self.met_apex = False


class Profile:
    """look: seconds between two looks at the board; outside: share of free time spent out in first person;
    min_chance: least success accepted; rest_at: stress that sends someone to bed (2 = never);
    care: shares meals; best_team: picks the best people, else whoever is free; skill: first person skill."""

    def __init__(self, name, look, outside, min_chance, rest_at, care, best_team, skill, max_out=3, board=True):
        self.name, self.look, self.outside, self.min_chance = name, look, outside, min_chance
        self.rest_at, self.care, self.best_team, self.skill = rest_at, care, best_team, skill
        self.max_out, self.board = max_out, board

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
            p.health -= APEX_DAMAGE
            ship.apex_leaves("fed")
            if p.health <= 0:
                self.die(ship, p, "apex")
        elif rng.random() < APEX_DRIVEN_OFF:
            ship.apex_leaves(rng.choice(("starved", "repelled")))
        else:
            ship.apex_leaves("fed")   # on the lamps around

    def play(self, ship, p):
        self.live_body(ship, p)
        self.meet_apex(ship, p)
        if ship.elapsed < p.busy_until:
            return
        if p.task:
            task, p.task = p.task, None
            self.come_back(ship, p, *task)
            return
        if ship.elapsed >= p.next_look:
            p.next_look = ship.elapsed + self.look
            if self.board:
                self.look_at_board(ship, p)
            if self.board and p.hunger < 35.0 and not p.rations:
                self.go_out(ship, p, hungry=True)
            elif ship.rng.random() < self.outside * self.look / 120.0:
                self.go_out(ship, p)

    # ---- body --------------------------------------------------------------------------------
    def live_body(self, ship, p):
        p.hunger = max(0.0, p.hunger - ship.d.hunger_per_hour * 5.0 / ship.hour)
        if p.hunger < 45.0 and p.rations > 0:
            p.rations -= 1
            p.hunger += RATION_FOOD
            ship.stats["player_rations"] += 1
        if p.hunger <= 0:
            ship.stats["player_starving_s"] += 5
            p.health += ship.d.starving_per_hour * 5.0 / ship.hour
            if p.health <= 0:
                self.die(ship, p, "hunger")
        else:
            p.health = min(100.0, p.health + 0.05)

    def die(self, ship, p, why):
        ship.note("player_down", why)
        p.health, p.hunger = 100.0, max(p.hunger, 50.0)
        p.task = None
        ship.faint(ship.d.hours_lost)
        p.busy_until = ship.elapsed

    # ---- board -------------------------------------------------------------------------------
    def look_at_board(self, ship, p):
        for a in ship.agents.values():
            if a.status == "Available" and a.stress >= self.rest_at:
                ship.rest(a)
        self.hand_out_gear(ship)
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
    def go_out(self, ship, p, hungry=False):
        if hungry:
            zones = [z for z in ship.known if any(r.startswith("Resource.Food") for r in ship.d.zones[z]["stocks"])]
            self.leave(ship, p, "eat", min(zones, key=lambda z: ship.d.zones[z]["travel"]))
            return
        targets = [(2.0 + 2.0 * i.severity, "repair", i.zone) for i in ship.incidents]
        targets += [(1.5 + n.pressure, "nest", n.zone) for n in ship.nests if n.known and n.growth >= 0.2 and p.ammo > 5]
        targets += [(3.0 * ship.level[z], "heart", z) for z in ship.hearts.values() if ship.level[z] > 0.35]
        need = (2.0 if p.hunger + 30 * p.rations < 60 else 0.0) + (1.5 if p.ammo < 15 else 0.0) + 1.0
        lootable = sorted(z for z in ship.known if sum(ship.zone_stock[z].values()) >= 1)
        if lootable:
            targets.append((need, "loot", ship.rng.choice(lootable)))
        if not targets:
            return
        weights = [t[0] ** (2 if self.best_team else 1) for t in targets]
        self.leave(ship, p, *ship.rng.choices(targets, weights)[0][1:])

    def leave(self, ship, p, what, zone):
        if p.ammo < 10:  # rounds the crew brought back, taken at the control room (Dispatch Supply Locker)
            p.ammo += int(ship.take(ship.stock, "Resource.Ammo", 2.0) * ROUNDS_PER_UNIT)
        cost = ship.d.zones.get(zone, {}).get("travel", QUARTER_COST) * ship.way_ratio(zone, crew=False)
        work = ship.rng.uniform(*(LOOT_SECONDS if what in ("loot", "eat") else REPAIR_SECONDS))
        p.task, p.met_apex = (what, zone), False
        p.busy_until = ship.elapsed + 2 * cost * WALK_SECONDS_PER_COST + work
        ship.stats["outings"] += 1
        ship.stats["outing_" + what] += 1

    def come_back(self, ship, p, what, zone):
        rng = ship.rng
        danger = ship.danger(zone, apex=False)
        for _ in range(poisson(rng, danger * FIGHTS_PER_DANGER)):
            ship.note("fight", zone)
            rounds = rng.randint(*ROUNDS_PER_FIGHT)
            armed = p.ammo >= rounds and p.weapon > 0.05
            fired = min(p.ammo, rounds)
            p.ammo -= fired
            p.weapon = max(0.0, p.weapon - fired * WEAPON_WEAR_PER_ROUND)
            ship.stats["rounds_fired"] += fired
            ship.stats["fights_unarmed"] += not armed
            if rng.random() < DEATH_PER_FIGHT * (1.0 if armed else MELEE_DEATH) * (1.5 - self.skill):
                self.die(ship, p, "fight")
                return
        self.open_shortcut(ship, p, zone)
        p.weapon = min(1.0, p.weapon + 0.15)  # a repair kit or the workbench between two outings
        # Something is always picked up on the way.
        looting = 1.0 if what in ("loot", "eat") else 0.4
        p.rations += what == "eat"  # someone hungry searches until there is something
        stock = ship.zone_stock.get(zone, {})
        p.ammo += int(ship.take(stock, "Resource.Ammo", rng.randint(*AMMO_UNITS_FOUND) * looting) * ROUNDS_PER_UNIT)
        p.rations += int(rng.randint(*RATIONS_FOUND) * looting + rng.random() * 0.5)
        if rng.random() > self.skill:
            return
        if what == "repair":
            for i in [i for i in ship.incidents if i.zone == zone]:
                ship.resolve_incident(i, "player")
        elif what == "nest":
            for n in [n for n in ship.nests if n.zone == zone][:2]:
                ship.hurt_nest(n, 150.0)
        elif what == "heart":
            ship.kill_heart(zone)
        elif zone in ship.zone_stock and rng.random() < 0.5:
            for r in list(ship.zone_stock[zone]):
                ship.stock[r] += ship.take(ship.zone_stock[zone], r, 1.0)

    def open_shortcut(self, ship, p, zone):
        for tag in ship.shut_shortcuts(zone):
            if ship.rng.random() < (SHORTCUT_TOLD if tag in ship.spotted else SHORTCUT_SEEN):
                ship.open_shortcut(tag)
                p.busy_until = ship.elapsed + ship.rng.uniform(*SHORTCUT_SECONDS)
                return


PROFILES = [
    Profile("gestionnaire", look=20, outside=0.15, min_chance=0.55, rest_at=0.5, care=True, best_team=True, skill=0.7),
    Profile("equilibre", look=45, outside=0.5, min_chance=0.5, rest_at=0.6, care=True, best_team=True, skill=0.75),
    Profile("explorateur", look=90, outside=1.6, min_chance=0.4, rest_at=0.8, care=False, best_team=True, skill=0.85, max_out=2),
    Profile("prudent", look=30, outside=0.25, min_chance=0.7, rest_at=0.35, care=True, best_team=True, skill=0.6, max_out=2),
    Profile("temeraire", look=20, outside=0.8, min_chance=0.0, rest_at=2.0, care=False, best_team=False, skill=0.6, max_out=4),
    Profile("debutant", look=100, outside=0.4, min_chance=0.0, rest_at=2.0, care=False, best_team=False, skill=0.5, max_out=2),
    Profile("absent", look=60, outside=0.0, min_chance=2.0, rest_at=2.0, care=False, best_team=False, skill=0.0, board=False),
]
