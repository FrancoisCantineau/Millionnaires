"""A whole game of Millionnaires, without Unreal: every system that runs on time, together.

It mirrors the C++ rules (Dispatch, ShipWorld, CreatureNests, OrganicGrowth, PlanetWeather,
ApexCreature, ShipShortcuts, MissionCampaign, PlayerRecovery and their bridges) with the values read by game_data.py. What the code cannot tell, how a person plays in
first person, is an assumption: see profiles.py. One step is 5 real seconds.
"""
import heapq
import math
import random
from collections import Counter

from farm import STARTING, TENDING, Farm, Pantry
from campaign_rules import OTHER_DANGER, Campaign, mission_of
from talents import CrewTalents

STEP = 5.0


def under(tag, parent):
    return tag == parent or tag.startswith(parent + ".")


class Agent:
    def __init__(self, data):
        self.id, self.skills, self.traits = data["id"], data["skills"], data["traits"]
        self.carry, self.tough, self.composure = data["carry"], data["tough"], data["composure"]
        self.gear = [[g, 1.0] for g in data["gear"]]
        self.status = "Available" if data["at_start"] else "NotRecruited"
        self.health, self.stress, self.fatigue = 1.0, 0.0, 0.0
        self.rest_until, self.missing_zone = 0.0, None
        self.xp, self.mission = Counter(), None

    @property
    def in_crew(self):
        return self.status in ("Available", "Mission", "Recovering", "Resting", "Field")

    @property
    def aboard(self):
        return self.status in ("Available", "Recovering", "Resting")


class Incident:
    def __init__(self, tag, zone, severity, kind, start, systems, depth=0, source=None):
        self.tag, self.zone, self.severity, self.kind, self.start = tag, zone, severity, kind, start
        self.systems, self.depth, self.source = set(systems), depth, source
        self.stage, self.next_offer, self.done = 0, 0.0, False


class Nest:
    def __init__(self, kind, zone, growth, props, rng, now):
        self.kind, self.zone, self.growth, self.props = kind, zone, growth, props
        self.known, self.health01 = False, 1.0
        self.next_spread = now + rng.uniform(*props["spread_interval_hours"])

    @property
    def pressure(self):
        if self.growth >= 1.0:
            return self.props["pressure_mature"]
        return self.props["pressure_growing" if self.growth >= self.props["growing_from"] else "pressure_seed"]

    @property
    def max_health(self):
        return self.props["max_health_seed"] + self.growth * (self.props["max_health_mature"] - self.props["max_health_seed"])


class Apex:
    """La Veilleuse. All her times are game seconds; an encounter runs on the player's outing."""
    def __init__(self, rest):
        self.zone, self.previous = None, None
        self.rest, self.appetite, self.satiety = rest, 0.0, 0.0
        self.visit, self.stay, self.blackouts = 0.0, 0.0, 0


class ShipCampaign(Campaign):
    """The repair missions of the player, on the incidents, stocks and dangers of the ship."""

    def __init__(self, ship):
        super().__init__(ship.rng)
        self.ship = ship

    def note(self, what, name):
        self.ship.note("campaign_" + what.replace(" ", "_"), name)

    def _team_on(self, node):
        row = mission_of(node.row)
        return any(m["zone"] == row["zone"] and self.ship.d.missions[m["name"]].get("script")
                   and any(self.ship.repair_of(i) == m["name"] for i in self.problems(node)) for m in self.ship.missions)

    def _on_the_way(self, node):
        return self.ship.player.node is node or self._team_on(node)

    def problems(self, node):
        """Its incidents. The substation only counts a real blackout (LinkedSystem)."""
        row = mission_of(node.row)
        return [i for i in self.ship.incidents if under(i.tag, row["incident"]) and under(i.zone, row["zone"])
                and (row.get("asset") or "Power" in i.systems)]

    def _effects(self, rows):
        ship = self.ship
        for row in rows:
            if row[0] == "incident":
                kind = ship.d.incident_kinds[row[1]]
                if not any(i.tag == kind["tag"] and i.zone == row[2] for i in ship.incidents):
                    ship.trigger_kind(row[1], row[2])
            elif row[0] == "end":
                for i in [i for i in ship.incidents if under(i.tag, row[1]) and under(i.zone, row[2])]:
                    ship.resolve_incident(i, "campaign")
            elif row[0] == "stock":
                store = ship.zone_stock.get(row[1], {})
                for resource in store:
                    if under(resource, row[2]):
                        store[resource] *= 1.0 - row[3]
                if row[4] and row[2] in store:
                    store[row[2]] = min(ship.d.zones[row[1]]["stocks"][row[2]][1], store[row[2]] + row[4])
            elif row[0] == "danger":
                key = (row[1], "MissionCampaign")
                ship.danger_mods[key] = min(0.5, max(-0.5, ship.danger_mods.get(key, 0.0) + row[2]))
                if row[3]:
                    ship.known.add(row[1])

    def update(self, now):
        self.now = now
        for node in self.nodes.values():
            there = bool(self.problems(node))
            if node.state != "open" and there:
                self._open(node, "by itself", effects=False)   # a random incident brought its mission
            elif node.state == "open" and not there and not node.done:
                self._end(node, "SUCCEEDED")                   # a team, or something else, fixed it
        self._tick()


class Ship:
    def __init__(self, data, profile, seed):
        self.d, self.profile, self.rng = data, profile, random.Random(seed)
        self.elapsed = 0.0   # real time = the Dispatch's own clock
        self.clock = 0.0     # game clock, also moved by a faint (AdvanceTime)
        self.hour = data.clock.DayLengthSeconds / 24.0
        self.dispatch_day = 1
        self.stats, self.food_lost, self.log = Counter(), Counter(), []
        self.agents = {c["id"]: Agent(c) for c in data.crew}
        self.talents = CrewTalents(data)
        self.stock = Counter(data.stockpile)
        self.armory = [[g, c] for g, c in data.armory]
        self.zone_stock = {z: {r: v[0] for r, v in p["stocks"].items()} for z, p in data.zones.items()}
        self.known = {z for z, p in data.zones.items() if p["known"]}
        self.danger_mods = {}
        self.offers, self.missions, self.done_once = [], [], set()
        self.next_purge = {}
        self.next_offer = self.rng.uniform(*data.dispatch.OfferIntervalRangeSec)
        self.incidents = []
        self.next_random = self._incident_delay()
        self.nests = [Nest(k, z, g, data.nest_kinds[k], self.rng, 0.0) for k, z, g in data.starting_nests]
        self.level = {a: p["start"] for a, p in data.areas.items()}
        self.links = {a: list(n) for a, n in data.growth_links.items()}
        if data.growth_ship.bImportZoneNeighbours:
            for zone, neighbours in data.neighbours.items():
                for other in neighbours:
                    self.level.setdefault(zone, 0.0), self.level.setdefault(other, 0.0)
                    self.links.setdefault(zone, []).append(other)
                    self.links.setdefault(other, []).append(zone)
            self.links = {a: sorted(set(n)) for a, n in self.links.items()}
        self.scorched, self.repaired, self.stage = {}, {}, {}
        self.hearts = {i: zone for i, zone in enumerate(data.hearts)}
        self.weather, self.weather_cooldown = None, {}
        self.next_weather = data.weather.FirstEventAfterHours * self.hour
        self.growth_timer = 0.0
        self.apex = Apex(data.apex.GraceHours * self.hour)
        self.opened, self.spotted, self.ways = set(), set(), {}
        self.bodies = []     # crew members down in the ship, with what they carried
        self.campaign = ShipCampaign(self) if data.campaign_on else None
        self.farms = {f["zone"]: Farm(self, f) for f in data.farms}
        self.pantry = Pantry(self) if data.food_on else None
        self.player = profile.start(self)

    # ---- helpers ---------------------------------------------------------------------------
    @property
    def day(self):
        return 1 + int((self.clock / self.hour + self.d.clock.StartHour) // 24)

    def note(self, kind, text=""):
        """Something the player notices."""
        self.stats[kind] += 1
        self.log.append((self.elapsed, kind, text))

    def _incident_delay(self):
        s = self.d.incidents
        hours = max(s.MinGameHoursBetweenRandomIncidents, self.rng.expovariate(1.0 / s.MeanGameHoursBetweenRandomIncidents))
        return self.clock + hours * self.hour

    def danger(self, zone, apex=True):
        """apex: counts La Veilleuse. For the player she is not one more fight: she quiets the others."""
        base = self.d.zones[zone]["danger"] if zone in self.d.zones else OTHER_DANGER.get(zone, 0.0)
        mods = sum(v for (z, _s), v in self.danger_mods.items() if under(zone, z))
        nests = min(self.d.nest_zone.MaxDanger, self.d.nest_zone.DangerPerPressure * self.pressure(zone))
        level = self.level.get(zone, 0.0)
        growth = self.d.growth_zone.DangerAtFull * level if level >= 0.2 else 0.0
        visitor = self.d.apex_zone.Danger if apex and self.apex.zone and under(zone, self.apex.zone) else 0.0
        return min(1.0, max(0.0, base + mods + nests + growth + visitor))

    def pressure(self, zone):
        return sum(n.pressure for n in self.nests if n.zone == zone)

    def add_danger(self, zone, source, delta):
        key = (zone, source)
        self.danger_mods[key] = min(1.0, max(0.0, self.danger_mods.get(key, 0.0) + delta))

    def food(self):
        return sum(v for r, v in self.stock.items() if under(r, "Resource.Food"))

    def mouths(self):
        return sum(a.in_crew for a in self.agents.values())

    def zone_food(self):
        return sum(v for s in self.zone_stock.values() for r, v in s.items() if under(r, "Resource.Food"))

    def take(self, store, resource, amount):
        taken = 0.0
        for key in list(store):
            if under(key, resource) and store[key] > 0 and taken < amount:
                part = min(store[key], amount - taken)
                store[key] -= part
                taken += part
        return taken

    # ---- crew ------------------------------------------------------------------------------
    def quality(self, gear):
        return 0.5 + 0.5 * gear[1]

    def skill(self, agent, name):
        bonus = sum(self.d.gear[g[0]]["skills"].get(name, 0) for g in agent.gear if g[1] > 0)
        return min(10.0, agent.skills.get(name, 0) + agent.xp[name] // self.d.dispatch.SkillXPPerPoint + bonus)

    def gear_sum(self, agent, key):
        return sum(self.d.gear[g[0]][key] * self.quality(g) for g in agent.gear if g[1] > 0)

    def combat(self, team):
        miss = 1.0
        for a in team:
            miss *= 1.0 - min(1.0, self.gear_sum(a, "combat"))
        return 1.0 - miss

    def where(self, zone, mission=None):
        """What the talents look at: the traits of the zone, the kind of mission."""
        tags = {"Zone.Trait." + t for t in self.d.zones.get(zone, {}).get("traits", ())}
        return frozenset(tags | {self.d.missions[mission]["type"]} if mission else tags)

    def talent(self, agent, stat):
        """CrewTalentsDispatchService::GetStatNow."""
        m = agent.mission
        if m:
            return self.talents.stat_in_team(agent.id, stat, self.where(m["zone"], m["name"]), [a.id for a in m["team"]])
        return self.talents.stat(agent.id, stat)

    def add_stress(self, agent, amount):
        if amount > 0:
            amount *= (1.0 - agent.composure) * self.talent(agent, "StressTaken")
        agent.stress = min(1.0, max(0.0, agent.stress + amount))

    def crew_stress(self, amount):
        for a in self.agents.values():
            if a.in_crew:
                self.add_stress(a, amount)

    def damage(self, agent, amount, mission, takedown=True):
        amount *= 1.0 - min(0.9, agent.tough + self.gear_sum(agent, "protection"))
        amount *= self.talent(agent, "DamageTaken")
        self.add_stress(agent, amount * 0.5)
        agent.health = max(0.0 if takedown else 0.05, agent.health - amount)
        if agent.health <= 0:
            missing = self.rng.random() < self.d.dispatch.MissingInsteadOfDeathChance01
            self.lose(agent, mission, "Missing" if missing else "Dead")

    def lose(self, agent, mission, status):
        agent.status, agent.mission = status, None
        zone = mission["zone"] if mission else None
        agent.missing_zone = zone
        if mission and agent in mission["team"]:
            mission["team"].remove(agent)
        self.note("agent_" + status.lower(), agent.id)
        if zone:
            self.add_danger(zone, "Losses", 0.1)
        self.crew_stress(self.d.dispatch.StressOnCrewLoss01)

    def recruit(self, status, zone=None):
        """Someone new, or someone missing brought back (from this zone when one is given)."""
        found = [a for a in self.agents.values() if a.status == status and zone in (None, a.missing_zone)]
        if not found:
            return None
        agent = self.rng.choice(found)
        agent.health = max(agent.health, 0.3)
        self.bodies = [b for b in self.bodies if b["id"] != agent.id]   # their body leaves the level, with its things
        agent.status = "Recovering" if agent.health < self.d.dispatch.RecoveryHealthThreshold01 else "Available"
        self.crew_stress(-self.d.dispatch.StressReliefOnCrewFound01 if status == "Missing" else 0.0)
        self.note("agent_found", agent.id)
        return agent

    def tick_crew(self, dt):
        s = self.d.dispatch
        days = dt / s.SecondsPerDay
        self.talents.pass_days(days)
        for a in self.agents.values():
            if not a.aboard:
                continue
            resting = a.status == "Resting"
            if a.health < 1.0:
                heal = min(1.0 - a.health, s.HealthRegenPerDay * days)
                if a.status == "Recovering" and self.stock["Resource.Medical"] > 0:
                    extra = min(1.0 - a.health, s.HealthRegenPerDay * s.MedicalRegenMultiplier * days) - heal
                    used = self.take(self.stock, "Resource.Medical", extra * s.MedicalUnitsPerHealth)
                    self.stats["medical_used"] += used
                    heal += used / s.MedicalUnitsPerHealth
                a.health = min(1.0, a.health + heal)
            a.stress = max(0.0, a.stress - s.StressDecayPerDay * (s.RestStressDecayMultiplier if resting else 1) * days)
            a.fatigue = max(0.0, a.fatigue - s.FatigueDecayPerDay * (s.RestFatigueDecayMultiplier if resting else 1) * days)
            if a.status == "Recovering" and a.health >= s.RecoveryHealthThreshold01:
                a.status = "Available"
            elif resting and self.elapsed >= a.rest_until:
                a.status = "Available"

    def can_go(self, a):
        s = self.d.dispatch
        return a.status == "Available" and a.health >= s.MinHealthToGo01 and a.stress < s.RefuseMissionStress01

    def rest(self, a):
        a.status, a.rest_until = "Resting", self.elapsed + self.d.dispatch.DefaultRestHours * self.d.dispatch.SecondsPerDay / 24.0
        self.stats["rests"] += 1

    # ---- relay of the player ---------------------------------------------------------------
    def next_member(self, worth=lambda agent: 0.0):
        """DispatchCrewRosterProvider: the fittest of those the Dispatch could send, unless the player picks (worth)."""
        free = [a for a in self.agents.values() if self.can_go(a)]
        return max(free, key=lambda a: a.health * 0.6 + (1 - a.stress) * 0.4 + worth(a), default=None)

    def player_fell(self, crew_id, zone, belongings):
        if crew_id not in self.agents:
            self.agents[crew_id] = Agent(self.d.officer)
        self.lose(self.agents[crew_id], None, "Missing")
        self.agents[crew_id].missing_zone = zone
        self.add_danger(zone, "Losses", 0.1)
        self.bodies.append({"id": crew_id, "zone": zone, "things": belongings})

    def body_saved(self, body):
        if body not in self.bodies:
            return
        self.bodies.remove(body)
        agent = self.agents[body["id"]]
        agent.status, agent.health, agent.missing_zone = "Recovering", self.d.saved_health, None
        self.crew_stress(-self.d.dispatch.StressReliefOnCrewFound01)
        self.note("body_saved", agent.id)
        self.talents.add_bond(agent.id, self.player.crew_id, self.d.rescue_bond)
        self.talents.injure(agent.id, self.rng)

    # ---- offers ----------------------------------------------------------------------------
    def busy_zones(self):
        return {o["zone"] for o in self.offers} | {m["zone"] for m in self.missions}

    def pick_zone(self, definition):
        zone = definition.get("zone")
        busy = self.busy_zones()
        if zone:
            return None if zone in busy else zone
        found = []
        for z in sorted(self.known - busy):
            amount = sum(v for r, v in self.zone_stock[z].items() if under(r, definition["haul"]))
            if amount < 2.0:
                continue
            travel, danger = self.d.zones[z]["travel"], self.danger(z)
            score = {"NEAREST": travel, "RICHEST": -amount, "SAFEST": danger,
                     "BALANCED": travel + danger * 10.0 - amount * 0.1}[definition["preference"]]
            found.append((score, z))
        if not found:
            return None
        found.sort()
        best = found[:self.d.pick_among_best]
        return self.rng.choices([z for _s, z in best], [1.0 / (i + 1) for i in range(len(best))])[0]

    def make_offer(self, name, zone=None, requested=False):
        definition = self.d.missions[name]
        if zone is not None and zone in self.busy_zones():
            return None
        zone = zone or self.pick_zone(definition)
        if zone is None:
            return None
        rng = self.rng
        self.offers.append({"name": name, "zone": zone, "monster": min(10, rng.randint(1, 6) + round(self.danger(zone) * 3)),
                            "loot": rng.randint(2, 8), "trouble": rng.randint(0, 5),
                            "left": rng.uniform(90, 180) * (2 if requested else 1), "requested": requested})
        self.stats["offers"] += 1
        return self.offers[-1]

    def supply_low(self):
        return self.food() < self.d.upkeep["LowSupplyDays"] * self.d.upkeep["PerAgentPerDay"] * max(1, self.mouths())

    def tick_offers(self, dt):
        for offer in self.offers:
            offer["left"] -= dt
            if offer["left"] <= 0:
                self.stats["offers_expired"] += 1
        self.offers = [o for o in self.offers if o["left"] > 0]
        self.next_offer -= dt
        if self.next_offer > 0:
            return
        self.next_offer = self.rng.uniform(*self.d.dispatch.OfferIntervalRangeSec)
        # Repairs and purges are offered by the bridges: they do not take the place of the others.
        if sum(not self.d.missions[o["name"]].get("script") for o in self.offers) >= self.d.dispatch.MaxOpenOffers:
            self.stats["offers_blocked_full"] += 1
            return
        running = {o["name"] for o in self.offers} | {m["name"] for m in self.missions}
        pool = {}
        for name, m in self.d.missions.items():
            if m.get("script") or m["min_day"] > self.dispatch_day or name in running or name in self.done_once:
                continue
            need = self.d.dispatch.NeedOfferWeightMultiplier if m.get("haul") == "Resource.Food" and self.supply_low() else 1.0
            pool[name] = m["weight"] * need
        while pool:
            name = self.rng.choices(list(pool), list(pool.values()))[0]
            if self.make_offer(name):
                return
            del pool[name]

    # ---- missions --------------------------------------------------------------------------
    def chance(self, name, offer, team):
        m, s = self.d.missions[name], self.d.dispatch
        total = sum(m["skills"].values())
        value = m["base"] - offer["trouble"] * 0.02 - self.danger(offer["zone"]) * s.ZoneDangerPenaltyWeight
        for a in team:
            value += sum(self.skill(a, k) * w for k, w in m["skills"].items()) / total * 0.02 + self.gear_sum(a, "success")
        n = len(team)
        value += (n - 1) * s.TeamSizeBonusPerExtraAgent
        value -= (sum(a.stress for a in team) * s.StressPenaltyWeight + sum(a.fatigue for a in team) * s.FatiguePenaltyWeight
                  + sum(1 - a.health for a in team) * s.WoundPenaltyWeight) / n
        value -= self.pantry.malus() if self.pantry else 0.0
        value += self.talents.chance([a.id for a in team], self.where(offer["zone"], name))
        return min(0.95, max(0.05, value))

    def launch(self, offer, team):
        alone = [self.chance(offer["name"], offer, [a]) for a in self.agents.values() if self.can_go(a)]
        self.stats["choice"] += max(alone) - min(alone)   # how much it matters who goes
        self.offers.remove(offer)
        for a in team:
            a.status = "Mission"
            a.fatigue = min(1.0, a.fatigue + 0.2)
            self.add_stress(a, 0.05)
            for g in a.gear:
                g[1] = max(0.0, g[1] - self.d.gear[g[0]]["wear"])
            a.gear = [g for g in a.gear if g[1] > 0]
        mission = dict(offer, team=list(team), all=list(team), stage="Travel", outcome=None, haul=Counter(), modifier=0.0,
                       fired=set(), turned=False)
        mission["health"] = {a.id: a.health for a in team}
        for a in team:
            a.mission = mission
        self.missions.append(mission)
        if self.weather and self.weather["active"]:
            self.hit_by_weather(mission)
        self.stats["missions"] += 1
        self.enter(mission, "Travel")

    def travel_time(self, mission):
        cost = self.d.zones.get(mission["zone"], {}).get("travel", 0)
        base = cost * self.d.dispatch.SecondsPerTravelCostUnit * self.rng.uniform(0.85, 1.15) if cost else self.rng.uniform(6, 14)
        return base * self.way_ratio(mission["zone"], crew=True)

    def enter(self, m, stage):
        m["stage"], m["time"] = stage, 0.0
        if stage == "Work":
            m["length"] = self.rng.uniform(*self.d.missions[m["name"]]["work"])
        else:
            m["length"] = self.travel_time(m)
            if stage == "Return" and m["team"]:
                m["length"] *= 1 + self.d.dispatch.WoundedReturnSlowdown01 * (1 - min(a.health for a in m["team"]))
        m["length"] *= self.talents.duration(stage, [a.id for a in m["team"]], self.where(m["zone"], m["name"]))
        m["pending"] = sorted((self.rng.uniform(0.15, 0.85) * m["length"], e) for e in self.roll_events(m))

    def roll_events(self, m):
        stage, team, danger = m["stage"], m["team"], self.danger(m["zone"])
        traits = self.d.zones.get(m["zone"], {}).get("traits", set())
        combat = self.combat(team)
        table = {}

        def add(event, metric=0):
            e = self.d.events[event]
            fight = combat * e.get("CombatChanceReduction", 0) if e.get("bIsCombatEncounter") else 0.0
            # Defaults of UDispatchMissionEvent, for what the script does not say.
            table[event] = (e["base"] + metric * e.get("ChancePerDifficultyPoint", self.d.event_defaults["difficulty"])
                            + danger * e.get("ChancePerZoneDanger", self.d.event_defaults["danger"]) - fight)

        add("Creature", m["monster"])
        if stage != "Work" and "Dark" in traits:
            table["Blackout"] = self.d.events["Blackout"]["base"]
        if stage == "Travel":
            add("JammedDoor", m["trouble"])
            table["JammedDoor"] -= self.d.events["JammedDoor"]["ChanceReductionPerSkillPoint"] * max(self.skill(a, "Engineering") for a in team)
        if stage != "Return":
            add("Debris", m["trouble"])
        if stage == "Work":
            add("LuckyFind", m["loot"])
            if "Infested" in traits:
                add("Ambush", m["monster"])
            definition = self.d.missions[m["name"]]
            if definition.get("discovers"):
                table["Discover"] = 1.0
            if definition.get("survivors"):
                add("Survivor", m["loot"])
        if stage != "Travel" and "Cramped" in traits and any("Claustrophobic" in a.traits for a in team):
            table["Panic"] = self.d.events["Panic"]["base"]
        return [e for e, c in table.items() if e not in m["fired"] and self.rng.random() < c]

    def fire(self, m, event):
        if event in m["fired"] or not m["team"]:
            return
        m["fired"].add(event)
        self.stats["event_" + event] += 1
        rng, team, e = self.rng, m["team"], self.d.events[event]
        if event in ("Creature", "Ambush"):
            for a in team:
                for g in a.gear:
                    if self.d.gear[g[0]]["combat"] > 0:
                        g[1] = 0.0 if rng.random() < self.d.gear[g[0]]["break"] else max(0.0, g[1] - self.d.gear[g[0]]["wear_fight"])
                broken = sum(g[1] <= 0 for g in a.gear)
                self.stats["gear_broken"] += broken
                a.gear = [g for g in a.gear if g[1] > 0]
        if event == "Creature":
            weakest = min(team, key=lambda a: a.health)
            self.damage(weakest, rng.uniform(*e["DamageRange"]), m)
            self.add_stress(weakest, rng.uniform(*e["StressRange"]))
            self.add_danger(m["zone"], "CreatureSighted", e["Delta01"])
        elif event == "Ambush":
            for a in list(team):
                self.damage(a, rng.uniform(*e["DamageRange"]), m)
            self.add_danger(m["zone"], "Ambush", e["Delta01"])
            m["turned"] = True
        elif event == "Blackout":
            for a in team:
                self.add_stress(a, rng.uniform(*e["StressRange"]))
            m["length"] += rng.uniform(*e["SecondsRange"])
        elif event == "JammedDoor":
            m["length"] += rng.uniform(*e["SecondsRange"])
        elif event == "Debris":
            self.damage(rng.choice(team), rng.uniform(*e["DamageRange"]), m, takedown=False)
        elif event == "LuckyFind":
            self.bonus_find(m, 1.0)
        elif event == "Panic":
            victim = next((a for a in team if "Claustrophobic" in a.traits), None)   # may be lost since the draw
            if victim:
                self.add_stress(victim, rng.uniform(*e["StressRange"]))
            if victim and rng.random() < e["Chance01"]:
                self.lose(victim, m, "Missing")
        elif event == "Discover":
            self.known.add(m["zone"])
            self.note("zone_found", m["zone"])
        elif event == "Survivor":
            if not self.recruit("Missing", m["zone"]) and not self.recruit("NotRecruited"):
                self.recruit("Missing")

    def bonus_find(self, m, amount):
        store = self.zone_stock.get(m["zone"], {})
        lines = [r for r, v in store.items() if v > 0]
        if lines:
            r = self.rng.choice(lines)
            m["haul"][r] += self.take(store, r, amount)

    def nerve(self, m, can_flee):
        s = self.d.dispatch
        for a in list(m["team"]):
            if a.stress < s.PanicStress01:
                continue
            over = (a.stress - s.PanicStress01) / (1 - s.PanicStress01)
            if self.rng.random() >= s.PanicChance01 * (1 + over):
                continue
            if can_flee and a.stress >= s.FleeStress01 and self.rng.random() < s.FleeChance01:
                self.stats["fled"] += 1
                self.lose(a, m, "Missing")
                continue
            self.stats["panics"] += 1
            m["modifier"] -= s.PanicSuccessPenalty01
            for b in m["team"]:
                if b is not a:
                    self.add_stress(b, s.PanicStressToTeam01)

    def tick_missions(self, dt):
        for m in list(self.missions):
            m["time"] += dt
            while m["pending"] and m["pending"][0][0] <= m["time"]:
                self.fire(m, m["pending"].pop(0)[1])
                if m["turned"]:
                    break
            if not m["team"]:
                self.finish(m)
                continue
            if m["turned"] and m["stage"] != "Return":
                m["outcome"] = m["outcome"] or "Failure"
                self.enter(m, "Return")
            elif m["time"] < m["length"]:
                continue
            elif m["stage"] == "Travel":
                self.enter(m, "Work")
                self.nerve(m, True)
            elif m["stage"] == "Work":
                self.resolve(m)
                self.enter(m, "Return")
                self.nerve(m, False)
            else:
                self.finish(m)

    def resolve(self, m):
        definition = self.d.missions[m["name"]]
        chance = min(0.95, max(0.05, self.chance(m["name"], m, m["team"]) + m["modifier"]))
        roll = self.rng.random()
        m["outcome"] = "Success" if roll < chance else "Partial" if roll < chance + self.d.dispatch.PartialSuccessBand01 else "Failure"
        share = {"Success": 1.0, "Partial": self.d.dispatch.PartialHaulMultiplier, "Failure": 0.0}[m["outcome"]]
        store = self.zone_stock.get(m["zone"], {})
        if share and definition.get("haul"):
            wanted = sum((a.carry + self.gear_sum(a, "carry")) * self.talent(a, "Carry") for a in m["team"]) * share
            for r in [r for r in store if under(r, definition["haul"])]:
                part = self.take(store, r, wanted)
                m["haul"][r] += part
                wanted -= part
            if self.rng.random() < m["loot"] / 10.0:
                self.bonus_find(m, 2.0)

    def finish(self, m):
        self.missions.remove(m)
        outcome = m["outcome"] if m["team"] else "Wipeout"
        self.note("mission_" + (outcome or "Failure").lower(), m["name"])
        s, definition = self.d.dispatch, self.d.missions[m["name"]]
        gain = {"Success": 1.0, "Partial": 0.7}.get(outcome, 0.4)
        for a in m["team"]:
            a.status = "Recovering" if a.health < s.RecoveryHealthThreshold01 else "Available"
            for k, w in definition["skills"].items():
                a.xp[k] += gain * w
        self.after_mission(m, outcome, gain)
        if m["team"]:
            self.stock.update(m["haul"])
            self.stats["food_brought"] += sum(v for r, v in m["haul"].items() if under(r, "Resource.Food"))
        if outcome in ("Success", "Partial") and definition.get("once"):
            self.done_once.add(m["name"])
        zone = m["zone"]
        if outcome == "Success" and definition.get("purge"):
            for n in sorted((n for n in self.nests if n.zone == zone), key=lambda n: -n.max_health * n.health01)[:2]:
                self.hurt_nest(n, self.d.nest_dispatch.PurgeDamage)
        elif outcome == "Success" and m["name"] in (STARTING, TENDING):
            self.farms[zone].team_done(m["name"])
        elif outcome == "Success" and definition.get("script"):
            for i in [i for i in self.incidents if i.zone == zone and self.repair_of(i) == m["name"]]:
                self.resolve_incident(i, "dispatch")
        if m["team"] and outcome == "Success":
            self.point_out(zone)
        if m["team"]:
            for n in self.nests:
                if n.zone == zone and not n.known:
                    n.known = True
                    self.note("nest_found", zone)

    def after_mission(self, m, outcome, gain):
        """CrewTalentsDispatchBridge::HandleMissionFinished."""
        t, s = self.talents, self.d.talent_dispatch
        for a in m["all"]:
            a.mission = None if a.mission is m else a.mission
            if a in m["team"]:
                self.stats["levels"] += t.add_xp(a.id, self.d.mission_xp * gain)
                if m["health"][a.id] - a.health >= s.InjuryFromHealthLost01:
                    self.stats["injuries"] += t.injure(a.id, self.rng)
                continue
            for other in self.agents.values():
                bond = t.bond(other.id, a.id) if other is not a and other.in_crew else 0.0
                if bond > 0:
                    self.add_stress(other, bond * s.GriefStress01)
        change = {"Success": s.BondOnSuccess, "Partial": s.BondOnSuccess * 0.5, "Failure": -s.BondLossOnFailure}.get(outcome, 0.0)
        for i, a in enumerate(m["team"]):
            for b in m["team"][i + 1:]:
                t.add_bond(a.id, b.id, change)

    # ---- shortcuts -------------------------------------------------------------------------
    def usable_shortcuts(self, crew):
        """An elevator without current is no way through."""
        dark = [i.zone for i in self.incidents if "Power" in i.systems]
        return frozenset(t for t in self.opened if (s := self.d.shortcuts[t]) and (s["crew"] or not crew)
                         and not (s["kind"] == "ELEVATOR" and any(under(z, i) for z in (s["from"], s["to"]) for i in dark)))

    def minutes_from_home(self, usable):
        if usable not in self.ways:
            links = {}
            for a, b, minutes in self.d.walks + [(s["from"], s["to"], s["minutes"]) for s in map(self.d.shortcuts.get, usable)]:
                links.setdefault(a, []).append((b, minutes))
                links.setdefault(b, []).append((a, minutes))
            reached, queue = {}, [(0.0, self.d.home)]
            while queue:
                minutes, zone = heapq.heappop(queue)
                if zone not in reached:
                    reached[zone] = minutes
                    for other, more in links.get(zone, ()):
                        heapq.heappush(queue, (minutes + more, other))
            self.ways[usable] = reached
        return self.ways[usable]

    def way_node(self, zone):
        while zone and zone not in self.minutes_from_home(frozenset()):
            zone = zone.rpartition(".")[0]
        return zone

    def way_ratio(self, zone, crew):
        """Time of a trip with the shortcuts open now, over its usual time (1 = none helps)."""
        node = self.way_node(zone)
        usual = self.minutes_from_home(frozenset()).get(node, 0.0)
        if not self.opened or not usual:
            return 1.0
        ratio = self.minutes_from_home(self.usable_shortcuts(crew))[node] / usual
        return max(ratio, self.d.shortcut_dispatch.MinTravelMultiplier) if crew else ratio

    def shut_shortcuts(self, zone):
        """Those that open from here: a duct is cleared from either end, the rest from one side."""
        node = self.way_node(zone)
        return [t for t, s in self.d.shortcuts.items() if t not in self.opened
                and (s["from"] == node or s["kind"] == "DUCT" and s["to"] == node)]

    def open_shortcut(self, tag):
        self.opened.add(tag)
        self.stats["shortcuts"] += 1
        self.log.append((self.elapsed, "shortcut", tag))

    def point_out(self, zone):
        node = self.way_node(zone)
        found = next((t for t, s in self.d.shortcuts.items() if node in (s["from"], s["to"]) and s["crew"]
                      and t not in self.opened and t not in self.spotted), None)
        if found and self.rng.random() < self.d.shortcut_dispatch.PointOutChance:
            self.spotted.add(found)

    # ---- incidents -------------------------------------------------------------------------
    def repair_of(self, incident):
        for tag, mission, _severity in self.d.repair_rules:
            if under(incident.tag, tag):
                return mission
        return None

    def trigger(self, tag, zone, severity=0, kind=None, systems=(), depth=0, source=None):
        row = self.d.incident_kinds.get(kind)
        incident = Incident(tag, zone, severity, row, self.clock, systems, depth, source)
        self.incidents.append(incident)
        self.note("incident", "%s %s" % (tag, zone))
        self.stats["incident:" + tag] += 1
        self.reach_teams(incident)
        self.offer_repair(incident)
        if tag == "Incident.Fire" and self.level.get(zone, 0) > 0:
            self.scorch(zone, 0.15)
        return incident

    def trigger_kind(self, kind, zone, depth=0, source=None):
        row = self.d.incident_kinds[kind]
        return self.trigger(row["tag"], zone, row["severity"], kind, row["systems"], depth, source)

    def reach_teams(self, incident):
        for m in self.missions:
            if m["zone"] == incident.zone:
                m["modifier"] -= self.d.repairs.SuccessPenaltyPerSeverity * (incident.severity + 1)
                for a in m["team"]:
                    self.add_stress(a, self.d.repairs.StressPerSeverity * (incident.severity + 1))

    def offer_repair(self, incident):
        """Offered again RepairRetrySeconds after the last offer or team is gone, while the incident lasts."""
        for tag, mission, severity in self.d.repair_rules:
            if under(incident.tag, tag) and incident.severity >= severity:
                wait = self.elapsed + self.d.repairs.RepairRetrySeconds
                if any(x["name"] == mission and x["zone"] == incident.zone for x in self.offers + self.missions):
                    incident.next_offer = wait
                elif self.elapsed >= incident.next_offer:
                    if not any(m["zone"] == incident.zone for m in self.missions):   # MakeRoomForRepair
                        self.offers = [o for o in self.offers if o["zone"] != incident.zone or o.get("requested") or self.d.missions[o["name"]].get("script")]
                    if self.make_offer(mission, incident.zone):
                        incident.next_offer = wait
                return

    def resolve_incident(self, incident, by):
        if incident.done:
            return
        incident.done = True
        self.incidents.remove(incident)
        self.note("resolved", "%s %s %s" % (by, incident.tag, incident.zone))
        self.stats["resolved_by_" + by] += 1
        self.stats["incident_seconds"] += self.clock - incident.start
        if incident.tag == "Incident.Growth" and by != "growth":
            self.repaired[incident.zone] = self.clock + self.d.growth_ship.RepairHoldHours * self.hour
            self.scorch(incident.zone, self.d.growth_ship.RepairLevelDrop, self.d.growth_ship.RepairHoldHours)
        for child in [i for i in self.incidents if i.source is incident]:
            self.resolve_incident(child, "source")
        if not any(i.zone == incident.zone and self.repair_of(i) == self.repair_of(incident) for i in self.incidents):
            self.offers = [o for o in self.offers if not (o["zone"] == incident.zone and o["name"] == self.repair_of(incident))]

    def tick_incidents(self):
        for i in list(self.incidents):
            if i.done or not i.kind:
                continue
            if i.kind.get("auto_resolve") and self.clock >= i.start + i.kind["auto_resolve"]:
                self.resolve_incident(i, "time")
                continue
            stages = i.kind.get("escalation", [])
            while i.stage < len(stages) and self.clock >= i.start + stages[i.stage]["after"]:
                stage = stages[i.stage]
                i.stage += 1
                i.severity = max(i.severity, stage["severity"])
                i.systems |= set(stage.get("systems", ()))
                self.note("escalated", "%s %s" % (i.tag, i.zone))
                self.reach_teams(i)
                self.offer_repair(i)
                if stage.get("spread") and i.depth < i.kind.get("spread_depth", 1):
                    for other in self.d.neighbours.get(i.zone, ()):
                        if not any(j.tag == i.tag and j.zone == other for j in self.incidents):
                            self.trigger_kind(i.kind["asset"], other, i.depth + 1, i)
        for i in self.incidents:
            self.offer_repair(i)
        if self.clock < self.next_random:
            return
        self.next_random = self._incident_delay()
        if self.campaign and 0 < self.d.campaign_hold <= len(self.campaign.open_nodes()):
            self.stats["random_held"] += 1
            return
        if len(self.incidents) >= self.d.incidents.MaxActiveIncidentsForRandom:
            self.stats["random_blocked"] += 1
            return
        entries = [e for e in self.d.random_incidents if e["from_day"] <= self.day]
        if entries:
            entry = self.rng.choices(entries, [e["weight"] for e in entries])[0]
            tag = self.d.incident_kinds[entry["kind"]]["tag"]
            zones = [z for z in entry["zones"] if not any(i.tag == tag and i.zone == z for i in self.incidents)]
            if zones:
                self.trigger_kind(entry["kind"], self.rng.choice(zones))
                self.stats["random_incidents"] += 1

    # ---- nests -----------------------------------------------------------------------------
    def dark(self, zone):
        return any(i.zone == zone and ("Light" in i.systems or "Power" in i.systems) for i in self.incidents)

    def hurt_nest(self, nest, amount):
        nest.health01 -= amount / nest.max_health
        if nest.health01 <= 0 and nest in self.nests:
            self.nests.remove(nest)
            self.note("nest_destroyed", nest.zone)

    def tick_nests(self, hours):
        s, born = self.d.nests, []
        for n in list(self.nests):
            p = n.props
            speed = s.GlobalGrowthMultiplier * (self.d.nest_ship.DarkGrowthMultiplier if self.dark(n.zone) else 1.0)
            speed *= 1 + (self.d.nest_growth.NestGrowthAtFull - 1) * self.level.get(n.zone, 0.0)
            if self.apex.zone and under(n.zone, self.apex.zone):
                speed *= self.d.apex_nests.GrowthMultiplier
            before = n.pressure
            n.growth = min(1.0, n.growth + hours * speed / p["growth_hours"])
            n.health01 = min(1.0, n.health01 + p["heal_per_hour"] * hours)
            if n.pressure > before:
                self.nest_grew(n)
            for i in self.incidents:
                if i.zone == n.zone and i.tag == "Incident.Fire":
                    self.hurt_nest(n, self.d.nest_ship.FireDamagePerHour * (i.severity + 1) * hours * p["fire"])
            now = self.clock / self.hour
            if n.growth >= 1.0 and now >= n.next_spread:
                n.next_spread = now + self.rng.uniform(*p["spread_interval_hours"])
                if len(self.nests) + len(born) < s.MaxNests and self.rng.random() < p["spread_chance"]:
                    zone = self.spread_zone(n)
                    if zone and all(b.zone != zone for b in born):
                        born.append(Nest(n.kind, zone, 0.0, p, self.rng, now))
        for n in born:
            self.nests.append(n)
            self.stats["nest_spread"] += 1
            self.nest_grew(n)
        for zone in sorted({n.zone for n in self.nests}):
            for resource, per_day in self.d.nest_drain:
                lost = self.take(self.zone_stock.get(zone, {}), resource, per_day * self.pressure(zone) * hours / 24.0)
                if under(resource, "Resource.Food"):
                    self.food_lost["nests"] += lost

    def spread_zone(self, nest):
        count = Counter(n.zone for n in self.nests)
        limit = self.d.nests.MaxNestsPerZone
        linked = [z for z in self.d.nest_links.get(nest.zone, ()) if count[z] < limit]
        if count[nest.zone] < limit and (not linked or self.rng.random() < nest.props["same_zone_chance"]):
            return nest.zone
        return self.rng.choice(linked) if linked else None

    def nest_grew(self, nest):
        for m in self.missions:
            if m["zone"] == nest.zone:
                m["modifier"] -= self.d.nest_dispatch.SuccessPenaltyPerPressure * nest.pressure
                for a in m["team"]:
                    self.add_stress(a, self.d.nest_dispatch.StressPerPressure * nest.pressure)
                if not nest.known:
                    nest.known = True
                    self.note("nest_found", nest.zone)

    def refresh_purges(self):
        name, wait = "DA_DM_Purge_Nids", self.elapsed + self.d.nest_dispatch.PurgeRetrySeconds
        for zone in sorted({n.zone for n in self.nests if n.known}):
            known = sum(n.pressure for n in self.nests if n.known and n.zone == zone)
            if known < self.d.nest_dispatch.PurgeOfferPressure:
                continue
            if any(x["name"] == name and x["zone"] == zone for x in self.offers + self.missions):
                self.next_purge[zone] = wait
            elif self.elapsed >= self.next_purge.get(zone, 0.0) and self.make_offer(name, zone):
                self.next_purge[zone] = wait

    # ---- organic growth ----------------------------------------------------------------------
    def scorch(self, zone, drop, hours=None, fire=True):
        if zone not in self.level:
            return
        self.level[zone] = max(0.0, self.level[zone] - drop)
        self.scorched[zone] = self.clock + (hours or self.d.growth.ScorchHours) * self.hour
        if fire and drop >= self.d.nest_growth.MinLevelBurnt:
            for n in [n for n in self.nests if n.zone == zone]:
                self.hurt_nest(n, self.d.nest_growth.NestDamagePerLevelBurnt * drop * n.props["fire"])

    def kill_heart(self, zone):
        for key, where in list(self.hearts.items()):
            if where == zone:
                del self.hearts[key]
                self.note("heart_killed", zone)
        self.level[zone] = max(0.0, self.level[zone] - self.d.growth.HeartDeathLevelDrop)

    def area_rate(self, zone):
        rate = self.d.areas.get(zone, {"rate": 1.0})["rate"]
        for i in self.incidents:
            if i.zone == zone:
                rate *= {"Incident.Power": 1.5, "Incident.Fire": 0.0, "Incident.HullBreach": 0.4}.get(i.tag, 1.0)
        return rate * min(self.d.nest_growth.MaxGrowthMultiplier, 1 + self.d.nest_growth.GrowthPerPressure * self.pressure(zone))

    def tick_growth(self, hours):
        s, new = self.d.growth, {}
        for zone, level in self.level.items():
            scorched = self.scorched.get(zone, 0) > self.clock
            heart = zone in self.hearts.values()
            rate, delta = self.area_rate(zone), 0.0
            inflow = 0.0 if scorched else sum(s.SpreadPerHour * (self.level[o] - s.SpreadThreshold) / (1 - s.SpreadThreshold)
                                              for o in self.links.get(zone, ()) if self.level.get(o, 0) > s.SpreadThreshold)
            if not scorched:
                delta += s.GrowthPerHour * rate if heart else s.GrowthPerHour * s.SelfSustainFactor * rate if level >= s.SelfSustainLevel else 0
                delta += inflow * rate
            if not heart and inflow <= 0 and level < s.SelfSustainLevel:
                delta -= s.WitherPerHour
            new[zone] = min(self.d.areas.get(zone, {"max": 1.0})["max"], max(0.0, level + delta * hours))
        for n in self.nests:
            if n.growth >= 1.0 and n.zone in new and new[n.zone] < self.d.nest_growth.SeedUpToLevel:
                new[n.zone] += self.d.nest_growth.SporesPerHour * hours
        self.level = new
        for zone, level in new.items():
            self.growth_effects(zone, level, hours)

    def growth_effects(self, zone, level, hours):
        stage = sum(level >= t for t in (0.02, 0.2, 0.5, 0.8))
        old, self.stage[zone] = self.stage.get(zone, 0), stage
        if stage > old:
            self.note("growth_stage", "%s %d" % (zone, stage))
            if stage == 4 and not any(n.zone == zone for n in self.nests) and len(self.nests) < self.d.nests.MaxNests:
                kind = "DA_Nest_Spores"
                self.nests.append(Nest(kind, zone, 0.0, self.d.nest_kinds[kind], self.rng, self.clock / self.hour))
        if stage >= 2:
            for resource, per_hour in self.d.spoil:
                lost = self.take(self.zone_stock.get(zone, {}), resource, per_hour * level * hours)
                if under(resource, "Resource.Food"):
                    self.food_lost["growth"] += lost
        mine = next((i for i in self.incidents if i.tag == "Incident.Growth" and i.zone == zone), None)
        want = stage >= 3 and self.repaired.get(zone, 0) <= self.clock
        if mine and not want:
            self.resolve_incident(mine, "growth")
        elif want and not mine:
            systems = ("Light",) if stage == 3 else ("Light", "Door", "Power")
            self.trigger("Incident.Growth", zone, stage - 3, None, systems)
        elif mine and stage == 4 and mine.severity < 1:
            mine.severity, mine.systems = 1, {"Light", "Door", "Power"}
            self.note("escalated", "Incident.Growth " + zone)

    # ---- weather ---------------------------------------------------------------------------
    def tick_weather(self):
        w = self.weather
        if w:
            if not w["active"] and self.clock >= w["start"]:
                w["active"] = True
                self.note("weather", w["kind"])
                for m in self.missions:
                    self.hit_by_weather(m)
            peak = w["start"] + 0.5 * (w["end"] - w["start"])
            if not w["struck"] and self.clock >= peak:
                w["struck"] = True
                for rule in self.d.weather_incidents:
                    if rule["weather"] == w["kind"] and self.rng.random() < rule["chance"]:
                        self.trigger_kind(rule["kind"], self.rng.choice(rule["zones"]))
            if self.clock >= w["end"]:
                self.weather = None
        if self.clock < self.next_weather:
            return
        if self.weather:
            self.next_weather = self.clock + 0.5 * self.hour
            return
        self.next_weather = self.clock + self.rng.uniform(*self.d.weather.IntervalHours) * self.hour
        pool = {n: e for n, e in self.d.weather_events.items()
                if e["min_day"] <= self.day and self.weather_cooldown.get(n, 0) <= self.clock}
        if pool:
            name = self.rng.choices(list(pool), [e["weight"] for e in pool.values()])[0]
            e = pool[name]
            start = self.clock + self.rng.uniform(*e["forecast_lead_hours"]) * self.hour
            end = start + self.rng.uniform(*e["duration_hours"]) * self.hour
            self.weather_cooldown[name] = end + e["cooldown_hours"] * self.hour
            effects = dict((k, v) for k, v in e["effects"])
            self.weather = {"kind": e["kind"], "start": start, "end": end, "active": False, "struck": False,
                            "radio": max(effects.get(k, 0.0) for k in ("Interference", "Agitation", "Debris"))}

    def hit_by_weather(self, mission):
        mission["modifier"] -= 0.15 * self.weather["radio"]
        for a in mission["team"]:
            self.add_stress(a, 0.1 * self.weather["radio"])

    # ---- La Veilleuse ------------------------------------------------------------------------
    def apex_open(self, zone):
        """She cannot enter a zone whose lights are cut."""
        return not any("Light" in i.systems and under(zone, i.zone) for i in self.incidents)

    def tick_apex(self, dt):
        a, s = self.apex, self.d.apex
        if not self.d.apex_links or not self.d.apex_settings.bEnabled:
            return
        if a.zone is None:
            if a.rest > 0:
                a.rest -= dt
                return
            a.appetite += self.d.apex_settings.AppetiteMultiplier * dt / self.hour / s.HoursToHunger
            if a.appetite >= 1.0:
                here = self.profile.zone_of(self, self.player)
                near = self.d.apex_links.get(here, ())
                zones = [z for z in self.d.apex_links if z not in self.d.apex_safe and z != here and self.apex_open(z)]
                if not zones:
                    a.rest = self.hour
                    return
                a.zone, a.previous = self.rng.choices(zones, [0.1 if z in near else 1.0 for z in zones])[0], None
                a.appetite, a.satiety, a.blackouts = 0.0, 0.0, 0
                a.visit, a.stay = s.VisitHours * self.hour, self.rng.uniform(*s.HoursPerZone) * self.hour
                self.note("apex", "awake in " + a.zone)
                self.apex_hits_teams()
            return
        a.visit -= dt
        a.stay -= dt
        here = self.profile.zone_of(self, self.player)
        if here and (under(here, a.zone) or under(a.zone, here)):
            return    # with the player: Profile.meet_apex ends it
        if a.visit <= 0:
            self.apex_leaves("bored")
            return
        shut = not self.apex_open(a.zone)
        if a.stay > 0 and not shut:
            return
        if not shut:
            self.apex_drains()
        options = [z for z in self.d.apex_links[a.zone] if z not in self.d.apex_safe and self.apex_open(z)]
        if not options:
            if shut:
                self.apex_leaves("starved")
            else:
                a.stay = self.rng.uniform(*s.HoursPerZone) * self.hour
            return
        weights = [(1 + s.PlayerPull if z == here else 1.0) * (0.25 if z == a.previous else 1.0) for z in options]
        a.previous, a.zone = a.zone, self.rng.choices(options, weights)[0]
        a.stay = self.rng.uniform(*s.HoursPerZone) * self.hour
        self.stats["apex_moves"] += 1
        self.apex_hits_teams()
        for n in [n for n in self.nests if under(n.zone, a.zone)]:
            before = len(self.nests)
            self.hurt_nest(n, self.d.apex_nests.ArrivalDamage * n.props["light"])
            self.stats["apex_nests"] += before - len(self.nests)

    def apex_hits_teams(self):
        for m in self.missions:
            if under(m["zone"], self.apex.zone) or under(self.apex.zone, m["zone"]):
                m["modifier"] -= self.d.apex_dispatch.SuccessPenalty
                self.stats["apex_teams"] += 1
                for a in m["team"]:
                    self.add_stress(a, self.d.apex_dispatch.Stress)

    def apex_drains(self):
        a, s = self.apex, self.d.apex_ship
        if self.level.get(a.zone, 0.0) > 0:
            self.scorch(a.zone, self.d.apex_growth.ScorchAmount, self.d.apex_growth.ScorchHours)
        if any("Power" in i.systems and under(a.zone, i.zone) for i in self.incidents):
            return
        chance = s.FedBlackoutChance if a.satiety >= s.FedSatiety else s.PassingBlackoutChance
        if a.blackouts < s.MaxBlackoutsPerVisit and self.rng.random() < chance:
            a.blackouts += 1
            self.stats["apex_blackouts"] += 1
            self.trigger_kind(self.d.power_cut, a.zone)

    def apex_leaves(self, how):
        a = self.apex
        if how == "fed":
            a.satiety = 1.0
            self.apex_drains()
        self.note("apex", "gone: " + how)
        self.stats["apex_" + how] += 1
        a.rest = self.rng.uniform(*self.d.apex.RestHours) * self.hour
        if how in ("starved", "repelled"):
            a.rest *= self.d.apex.DrivenOffRestMultiplier
        a.zone = None

    # ---- time ------------------------------------------------------------------------------
    def new_dispatch_day(self):
        self.dispatch_day += 1
        full = self.d.upkeep["PerAgentPerDay"] * self.mouths()
        need = full * (self.pantry.portion if self.pantry else 1.0)
        got = self.take(self.stock, "Resource.Food", need)
        if full and self.pantry:
            self.pantry.day(got / full)
        if need and got < need - 1e-3:
            missing = 1 - got / need
            self.note("hunger", "%.0f%%" % (missing * 100))
            for a in self.agents.values():
                if a.in_crew:
                    a.health = max(0.05, a.health - self.d.upkeep["HealthLossPerDayIfShort"] * missing)
                    a.stress = min(1.0, a.stress + self.d.upkeep["StressGainPerDayIfShort"] * missing)
        for zone, props in self.d.zones.items():
            for r, (_initial, maximum, regen) in props["stocks"].items():
                if regen and not (zone in self.farms and under(r, "Resource.Food.Fresh")):
                    self.zone_stock[zone][r] = min(maximum, self.zone_stock[zone][r] + regen)
        for key in self.danger_mods:
            self.danger_mods[key] *= 1.0 - self.d.zone_settings.DangerFadePerDay01

    def advance_clock(self, dt):
        """What follows the game clock: the ship, not the Dispatch."""
        self.clock += dt
        hours = dt / self.hour
        self.tick_incidents()
        if self.campaign:
            self.campaign.update(self.clock)
        self.tick_nests(hours)
        self.growth_timer += dt
        if self.growth_timer >= self.d.growth.StepGameSeconds:
            self.tick_growth(self.growth_timer / self.hour)
            for farm in self.farms.values():
                farm.step(self.growth_timer / self.hour)
            self.growth_timer = 0.0
        if self.pantry:
            self.pantry.tick(hours)
        self.tick_weather()
        self.tick_apex(dt)

    def live(self, dt):
        """Everything but the player."""
        self.elapsed += dt
        self.advance_clock(dt)
        self.tick_offers(dt)
        self.tick_missions(dt)
        self.tick_crew(dt)
        self.refresh_purges()
        for farm in self.farms.values():
            farm.refresh_offers()
        if self.elapsed >= self.dispatch_day * self.d.dispatch.SecondsPerDay:
            self.new_dispatch_day()

    def faint(self, hours):
        """Hours lost waking up in the infirmary: the Dispatch follows the jump of the clock."""
        for _ in range(int(hours * self.hour / STEP)):
            self.live(STEP)
        self.stats["hours_lost"] += hours

    def step(self):
        self.live(STEP)
        self.profile.play(self, self.player)


def poisson(rng, mean):
    limit, k, p = math.exp(-mean), 0, 1.0
    while True:
        p *= rng.random()
        if p <= limit:
            return k
        k += 1
