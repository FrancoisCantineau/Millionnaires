"""The hydroponic farm: copy of HydroponicsSubsystem.cpp (StepFarm, Harvest, Tend) and of its bridges."""
STARTING, TENDING, PICKING = "DA_DM_Serre_Relancer", "DA_DM_Serre_Entretenir", "DA_DM_Serre_Recolter"


def under(tag, parent):
    return tag == parent or tag.startswith(parent + ".")


class Farm:
    def __init__(self, ship, config):
        self.ship, self.zone = ship, config["zone"]
        self.running, self.next_crop = config["running"], config["crop"]
        self.water, self.nutrients = config["water"], config["nutrients"]
        self.beds = [None] * config["beds"]    # None = empty
        self.next_offer, self.hurt = {}, set()
        if self.running:
            self.beds = [self.seed(k) for k in range(len(self.beds))]

    def seed(self, spread=None):
        """spread: index of a bed planted with the others, so that they do not ripen together."""
        ahead = self.ship.d.hydro.PlantingSpread01 * spread / max(1, len(self.beds) - 1) if spread else 0.0
        return {"crop": self.next_crop, "state": "growing", "growth": ahead, "health": 1.0, "left": 0.0, "units": 0.0}

    def count(self, state):
        return sum(b is not None and b["state"] == state for b in self.beds)

    def ripe_units(self):
        return sum(b["units"] for b in self.beds if b and b["state"] == "ripe")

    def incidents(self):
        return [i for i in self.ship.incidents if under(self.zone, i.zone)]

    def powered(self):
        return not any("Power" in i.systems for i in self.incidents())

    # ---- time ------------------------------------------------------------------------------
    def step(self, hours):
        s, ship = self.ship.d.hydro, self.ship
        for i in self.incidents():
            if id(i) not in self.hurt:
                self.hurt.add(id(i))
                for b in self.beds:
                    if b and b["state"] == "growing":
                        b["health"] = max(0.0, b["health"] - ship.d.crop_damage.get(i.tag, 0.0))
        power = self.running and self.powered()
        supply = not any(under(i.tag, "Incident.Water") for i in self.incidents())
        infestation = ship.level.get(self.zone, 0.0)
        food = s.SpeedWithoutNutrients + (1 - s.SpeedWithoutNutrients) * min(1.0, self.nutrients * 2)
        speed = food * (1 - infestation) if power and self.water > 0 else 0.0
        appetite = sum(ship.d.crops[b["crop"]]["Appetite"] for b in self.beds if b and b["state"] == "growing") / len(self.beds)
        water = -appetite * hours / s.TankLastsHours + (hours / s.TankFillHours if power and supply else 0.0)
        self.water = min(1.0, max(0.0, self.water + water))
        self.nutrients = max(0.0, self.nutrients - appetite * speed * hours / s.NutrientsLastHours)
        health = -(hours / s.DryDeathHours if self.water <= 0 else 0.0) - (0.0 if power else hours / s.DarkDeathHours)
        if infestation > s.SickFromInfestation:
            health -= (infestation - s.SickFromInfestation) / (1 - s.SickFromInfestation) * hours / s.InfestedDeathHours
        if health >= 0:
            health = hours / s.RecoveryHours
        stock = ship.zone_stock[self.zone]
        for b in self.beds:
            if not b:
                continue
            crop = ship.d.crops[b["crop"]]
            if b["state"] == "growing":
                b["health"] = min(1.0, b["health"] + health) if b["health"] > 0 else 0.0
                if b["health"] <= 0:
                    b["state"] = "dead"
                    ship.stats["farm_beds_lost"] += 1
                    continue
                b["growth"] += speed * hours / crop["GrowHours"]
                if b["growth"] >= 1:
                    b.update(state="ripe", left=crop["RipeHours"], units=crop["Yield"] * (0.4 + 0.6 * b["health"]))
                    stock[crop["produce"]] = stock.get(crop["produce"], 0.0) + b["units"]
                    ship.stats["farm_grown"] += b["units"]
            elif b["state"] == "ripe":
                b["left"] -= hours
                if b["left"] <= 0:
                    stock[crop["produce"]] = max(0.0, stock[crop["produce"]] - b["units"])
                    ship.stats["farm_wasted"] += b["units"]
                    b.update(state="dead", units=0.0)
        self.follow_stock()

    def follow_stock(self):
        """What the crew, the growth or a nest took from the zone empties the beds (ReduceRipe)."""
        stock = self.ship.zone_stock[self.zone]
        extra = self.ripe_units() - sum(v for r, v in stock.items() if under(r, "Resource.Food.Fresh"))
        for k, b in enumerate(self.beds):
            if extra > 0.05 and b and b["state"] == "ripe":
                taken = min(b["units"], extra)
                extra -= taken
                b["units"] -= taken
                if b["units"] <= 0.05:
                    self.beds[k] = self.seed()

    # ---- hands -----------------------------------------------------------------------------
    def start(self):
        if not self.running and self.powered():
            self.running = True
            self.beds = [b or self.seed(k) for k, b in enumerate(self.beds)]
            self.ship.note("farm_started", self.zone)

    def weed(self, drop):
        if drop > 0 and self.ship.level.get(self.zone, 0.0) > 0:
            self.ship.scorch(self.zone, drop, self.ship.d.hydro_growth.HoldHours, fire=False)

    def tend(self, compost):
        for k, b in enumerate(self.beds):
            if b and b["state"] == "dead":
                self.beds[k] = self.seed(k) if self.running else None
                self.nutrients = min(1.0, self.nutrients + self.ship.d.hydro.NutrientsPerDeadBed)
                self.weed(self.ship.d.hydro_growth.DropPerBedCleared)
        self.weed(self.ship.d.hydro_growth.DropPerTending)
        used = min(compost, (1 - self.nutrients) / self.ship.d.hydro.NutrientsPerCompost)
        self.nutrients += used * self.ship.d.hydro.NutrientsPerCompost
        return used

    def harvest(self):
        """Every ripe bed, by hand."""
        self.follow_stock()
        got, stock = 0, self.ship.zone_stock[self.zone]
        for k, b in enumerate(self.beds):
            if b and b["state"] == "ripe":
                units, produce = max(1, round(b["units"])), self.ship.d.crops[b["crop"]]["produce"]
                stock[produce] = max(0.0, stock[produce] - b["units"])
                got += units
                self.beds[k] = self.seed()
        self.ship.stats["farm_picked"] += got
        return got

    def needs_hands(self):
        s = self.ship.d.hydro_dispatch
        return self.running and (self.nutrients < s.TendBelowNutrients01 or self.count("dead") >= s.TendFromDeadBeds
                                 or self.ship.level.get(self.zone, 0.0) >= s.TendFromInfestation01)

    # ---- Dispatch --------------------------------------------------------------------------
    def refresh_offers(self):
        ship = self.ship
        known = self.zone in ship.known
        ripe = known and self.ripe_units() >= ship.d.hydro_dispatch.HarvestFromUnits
        for name, needed in ((STARTING, known and not self.running and self.powered()),
                             (TENDING, known and not ripe and self.needs_hands()), (PICKING, ripe)):
            mine = [o for o in ship.offers if o["name"] == name and o["zone"] == self.zone]
            if mine and not needed:
                ship.offers = [o for o in ship.offers if o not in mine]
                continue
            handled = bool(mine) or any(m["name"] == name and m["zone"] == self.zone for m in ship.missions)
            if not handled and needed and ship.elapsed >= self.next_offer.get(name, 0.0):
                handled = bool(ship.make_offer(name, self.zone))
            if handled:
                self.next_offer[name] = ship.elapsed + ship.d.hydro_dispatch.RetrySeconds

    def team_done(self, name):
        if name == STARTING:
            self.start()
        else:
            s, ship = self.ship.d.hydro_dispatch, self.ship
            carried = ship.take(ship.stock, "Resource.Compost", s.CompostPerMission)
            used = self.tend(carried + s.CompostOnSite)
            ship.stock["Resource.Compost"] += min(carried, carried + s.CompostOnSite - used)
            ship.stats["farm_tended"] += 1


class Pantry:
    """Copy of ProvisionsSubsystem.cpp and of its bridges: portions, hunger of the crew, what goes bad."""

    def __init__(self, ship):
        self.ship, self.hunger, self.portion, self.timer = ship, 0.0, 1.0, 0.0

    def stage(self):
        s = self.ship.d.provisions
        return "starving" if self.hunger >= s.StarvingFrom else "hungry" if self.hunger >= s.HungryFrom else "fed"

    def malus(self):
        return self.ship.d.provisions_dispatch.SuccessLossStarved * self.hunger

    def cold(self, zone):
        ship = self.ship
        if not any(under(zone, z) for z in ship.d.cold_zones):
            return False
        return not any(under(zone, i.zone) and ("Power" in i.systems or under(i.tag, "Incident.Cooling")) for i in ship.incidents)

    def spoil(self, store, cold, days):
        lost = 0.0
        for resource, becomes, chill, warm, ratio in self.ship.d.food_spoil:
            share = 1 - (1 - (chill if cold else warm)) ** days
            for key in [k for k in store if under(k, resource)]:
                part = store[key] * share
                store[key] -= part
                store[becomes] = store.get(becomes, 0.0) + part * ratio
                lost += part
        return lost

    def tick(self, hours):
        self.timer += hours
        step = self.ship.d.provisions.SpoilStepHours
        while self.timer >= step:
            self.timer -= step
            ship = self.ship
            ship.food_lost["stores"] += self.spoil(ship.stock, self.cold(ship.d.store_zone), step / 24)
            for zone, store in ship.zone_stock.items():
                if zone not in ship.d.never_spoils:
                    ship.food_lost["zones"] += self.spoil(store, self.cold(zone), step / 24)

    def day(self, eaten):
        """eaten: share of a full ration."""
        s, ship, before = self.ship.d.provisions, self.ship, self.stage()
        self.hunger += -s.ReliefPerFullDay if eaten >= s.EnoughPortion else (1 - eaten) * s.HungerPerEmptyDay
        self.hunger = min(1.0, max(0.0, self.hunger))
        if self.stage() != before:
            ship.note("crew_" + self.stage())
        if self.stage() != "fed":
            ship.stats["hungry_days"] += 1
        stress = ship.d.provisions_dispatch.StressPerDayStarved * self.hunger
        fresh = sum(v for r, v in ship.stock.items() if under(r, "Resource.Food.Fresh"))
        if eaten >= s.EnoughPortion and fresh >= 1:
            stress -= ship.d.provisions_dispatch.TreatStressRelief
            ship.stats["treats"] += 1
        for a in ship.agents.values():
            if a.in_crew:
                a.stress = min(1.0, max(0.0, a.stress + stress))
