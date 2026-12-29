"""What happens to the player on foot: searching containers, wearing weapons out, meeting creatures.

The numbers of the weapons, creatures, quirks and loot come from the game (game_data.py). How well a person
aims, dodges or hides is an ASSUMPTION, in capitals below: replace it with measures after the first play tests.
"""

# ---- Assumptions ---------------------------------------------------------------------------------
# Containers a zone is furnished with, by trait: the levels are not built yet.
CONTAINERS = {"Crew": ["Container.Locker", "Container.Fridge", "Container.Desk"],
              "Industrial": ["Container.Toolbox", "Container.Crate", "Container.Locker"],
              "Luxury": ["Container.Luggage", "Container.Safe", "Container.Desk"],
              "Sealed": ["Container.Safe", "Container.Locker"]}
CONTAINERS_ELSEWHERE = ["Container.Crate", "Container.Locker"]
MEDICAL_CONTAINER = "Container.Medical"
CREATURE_MIX = {"Lightbound": 0.35, "Stalker": 0.2, "Listener": 0.3, "Mimic": 0.15}
CREATURE_HEALTH = 100.0             # the source pawn is a Blueprint: weapons_content.py counts on about 100
SLIP_AWAY = (0.35, 0.35)            # chance to hide or go round it: base, plus this for a perfect player
SLIP_SECONDS = (15.0, 60.0)
AIM = (0.3, 0.5)                    # chance that an attack hits: base, plus this for a perfect player
CREATURE_HITS = {False: 0.45, True: 0.75}  # chance that its attack lands, from afar / at arm's length, for a skill of 0.5
AMBUSH = 0.35                       # share of the fights that start with its attack, out of the dark
FIRST_CONTACT = {False: 1.5, True: 0.6}    # seconds before its first attack: a gun reaches further
FROZEN_SHARE = 0.55                 # share of the fight the Lightbound spends in the beam of the lamp
BREAK_OFF_HEALTH = 35.0             # under this the player runs instead of finishing it
BREAK_OFF = 0.6
FISTS = {"BaseDamage": 8.0, "AttackRate": 1.5}


class Weapon:
    """One copy of a weapon (FWeaponState): its wear, its quirk, the rounds left in it."""

    def __init__(self, data, key, rng):
        self.key, self.stats = key, dict(data.weapons[key])
        s = self.stats
        self.melee = s["WeaponType"] == "MELEE"
        if rng.random() < data.quirk_chance:
            pool = [q for q in data.quirks if q["melee" if self.melee else "ranged"]]
            for stat, factor in rng.choices(pool, [q["weight"] for q in pool])[0]["stats"].items():
                name = {"Damage": "BaseDamage", "Wear": "WearPerAttack", "Rate": "AttackRate", "JamChance": "MaxJamChance",
                        "Magazine": "MaxAmmo"}.get(stat, stat)
                if name in s:      # Spread and Noise are left out
                    s[name] *= factor
        self.durability = rng.uniform(*data.condition_range[self.melee]) * s["MaxDurability"]
        self.ceiling = 1.0
        self.loaded = int(rng.uniform(*data.magazine_range) * s["MaxAmmo"])

    @property
    def condition(self):
        return self.durability / self.stats["MaxDurability"]

    @property
    def broken(self):
        return self.durability <= 0.0

    def hit_damage(self, creature, frozen):
        """Of one attack that hits, after wear and armour."""
        s = self.stats
        shots = s["ProjectilesPerShot"] * (s["BurstCount"] if s.get("TriggerMode") == "BURST" else 1)
        if s["ProjectilesPerShot"] > 1:
            shots *= 0.75      # part of the spread misses
        wear = s["BrokenDamageShare"] if self.broken else s["WornDamageShare"] + (1 - s["WornDamageShare"]) * min(1.0, self.condition / 0.7)
        table = creature["frozen"] if frozen and creature["frozen"] else creature["kinds"]
        # Several kinds: the best one counts.
        known = [table[k] for k in s["kinds"] if k in table]
        return s["BaseDamage"] * shots * wear * (max(known) if known else 1.0)

    def usable(self, ammo):
        if self.melee:
            return True
        return not self.broken and self.loaded + ammo[self.stats["ammo"]] > 0

    def power(self, ammo):
        """How much the player would rather hold this one."""
        if not self.usable(ammo):
            return 0.0
        s = self.stats
        shots = s["ProjectilesPerShot"] * (s["BurstCount"] if s.get("TriggerMode") == "BURST" else 1)
        value = s["BaseDamage"] * shots * min(s["AttackRate"], 2.0) * (0.4 + 0.6 * self.condition)
        rounds = 1.0 if self.melee else min(1.0, (self.loaded + ammo[s["ammo"]]) / max(2.0, 100.0 / (s["BaseDamage"] * shots)))
        return value * (0.6 if self.melee else rounds)


def patch_up(data, weapon):
    p = data.patch
    ceiling = max(weapon.ceiling - p["ceiling_loss"], min(weapon.ceiling, p["min_ceiling"]))
    weapon.ceiling = ceiling
    top = ceiling * weapon.stats["MaxDurability"]
    weapon.durability = max(weapon.durability, min(top, weapon.durability + p["amount"]))


def meet_creature(data, rng, skill, player, stat=lambda _name: 1.0):
    """One encounter. stat: what the crew member played changes (CrewTalents). Changes player.health / ammo / weapons; returns (seconds, what: 'hid' | 'won' | 'ran' | 'down', armed)."""
    seconds = rng.uniform(*SLIP_SECONDS)
    if rng.random() < SLIP_AWAY[0] + SLIP_AWAY[1] * skill:
        return seconds, "hid", None
    creature = data.creatures[rng.choices(list(CREATURE_MIX), list(CREATURE_MIX.values()))[0]]
    weapon = max(player.weapons, key=lambda w: w.power(player.ammo), default=None)
    if weapon and not weapon.usable(player.ammo):
        weapon = None
    armed = "bare" if weapon is None else "melee" if weapon.melee else "gun"
    aim, health = min(0.95, (AIM[0] + AIM[1] * skill) * stat("Aim")), CREATURE_HEALTH
    bite = creature["damage"] * stat("DamageTaken")
    close = armed != "gun"
    lands = CREATURE_HITS[close] * (1.5 - skill)
    period = creature["windup_time"] + creature["recovery_time"] + creature["cooldown"]
    t, next_bite, next_stagger = 0.0, FIRST_CONTACT[close], 0.0
    if rng.random() < AMBUSH * (1.5 - skill):
        player.health -= bite
        if player.health <= 0:
            return seconds, "down", armed
    while t < 90.0:
        # The creature's turn, as often as its cooldown allows.
        frozen = bool(creature["frozen"]) and rng.random() < FROZEN_SHARE
        while next_bite <= t:
            next_bite += period
            if not frozen and rng.random() < lands:
                player.health -= bite
                if player.health <= 0:
                    return seconds + t, "down", armed
                if player.health < BREAK_OFF_HEALTH and rng.random() < BREAK_OFF:
                    return seconds + t, "ran", armed
        if weapon is None:
            # Bare hands: nobody stays to fight.
            t += 1.0 / FISTS["AttackRate"]
            health -= FISTS["BaseDamage"] * (rng.random() < aim)
            if t > 6.0:
                return seconds + t, "ran", armed
        else:
            s = weapon.stats
            if not weapon.melee:
                if weapon.loaded <= 0:
                    spare = min(player.ammo[s["ammo"]], int(s["MaxAmmo"]) or 1)
                    if spare <= 0:
                        weapon = max((w for w in player.weapons if w.usable(player.ammo)), key=lambda w: w.power(player.ammo), default=None)
                        continue
                    one_by_one = s.get("bLoadsOneByOne")
                    spare = min(spare, 2) if one_by_one else spare
                    t += s["ReloadTime"] * (spare if one_by_one else 1) / stat("ReloadSpeed")
                    player.ammo[s["ammo"]] -= spare
                    weapon.loaded = spare
                    continue
                if weapon.condition < s["JamThreshold"] and rng.random() < s["MaxJamChance"] * (1 - weapon.condition / s["JamThreshold"]):
                    t += s["JamClearTime"]
                    player.jams += 1
                    continue
                shots = min(weapon.loaded, s["BurstCount"] if s.get("TriggerMode") == "BURST" else 1)
                weapon.loaded -= shots
                player.fired += shots
                if weapon.broken:
                    weapon = max((w for w in player.weapons if w.usable(player.ammo)), key=lambda w: w.power(player.ammo), default=None)
                    continue
                weapon.durability = max(0.0, weapon.durability - s["WearPerAttack"] * shots)
            t += 1.0 / min(s["AttackRate"], 2.5) + (s["ChargeTime"] if s.get("TriggerMode") == "CHARGE" else 0.0)
            if rng.random() < aim:
                if weapon.melee:
                    weapon.durability = max(0.0, weapon.durability - s["WearPerAttack"])
                damage = weapon.hit_damage(creature, frozen)
                health -= damage
                if damage >= creature["StaggerDamage"] and t >= next_stagger:
                    next_stagger = t + creature["StaggerCooldown"]
                    next_bite = max(next_bite, t + creature["StaggerTime"])
        if health <= CREATURE_HEALTH * creature["FleeHealth01"] or health <= 0:
            return seconds + t, "won", armed
    return seconds + t, "ran", armed


def containers_of(props):
    kinds = [c for trait in sorted(props["traits"]) for c in CONTAINERS.get(trait, ())]
    if any(r == "Resource.Medical" for r in props["stocks"]):
        kinds += [MEDICAL_CONTAINER] * 2
    return kinds or CONTAINERS_ELSEWHERE


def open_container(ship, zone):
    """Same rules as ZoneLootBridge: returns [(item, count)] and takes their units from the zone."""
    d, rng, props = ship.d, ship.rng, ship.d.zones.get(zone)
    if not props or rng.random() < d.container_empty:
        return []
    kind, stock = rng.choice(containers_of(props)), ship.zone_stock[zone]
    found = []
    for _ in range(rng.randint(*d.container_rolls)):
        items, weights = [], []
        for item, loot in d.loot.items():
            left = stock.get(loot["stock"], 0.0)
            if kind not in loot["containers"] or not loot["traits"] <= props["traits"] or left + 1e-3 < loot["units"]:
                continue
            fullness = min(1.0, left / max(1.0, props["stocks"].get(loot["stock"], (0, 0, 0))[1]))
            items.append(item)
            weights.append(loot["weight"] * (d.loot_min_weight + (1 - d.loot_min_weight) * fullness))
        if not items:
            break
        item = rng.choices(items, weights)[0]
        loot = d.loot[item]
        count = min(rng.randint(*loot["count"]), int((stock[loot["stock"]] + 1e-3) / loot["units"]))
        stock[loot["stock"]] = max(0.0, stock[loot["stock"]] - count * loot["units"])
        found.append((item, count))
    return found
