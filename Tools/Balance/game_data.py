"""Reads the tuning of the game where it really lives, so the simulation never drifts from it.

Three sources, none of them needs Unreal:
- C++ defaults of UPROPERTYs, read from the headers (`float Name = 4.f;`),
- Config/DefaultGame.ini, which overrides them,
- the tables of the content scripts (Content/Python/*.py), read as syntax trees, never executed.
"""
import ast
import re
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
PLUGINS = REPO / "Plugins"
SCRIPTS = REPO / "Content" / "Python"


# --------------------------------------------------------------------------------------------
# C++ defaults
# --------------------------------------------------------------------------------------------
_header_cache = {}


def _header(path):
    if path not in _header_cache:
        text = (PLUGINS / path).read_text(encoding="utf-8", errors="replace")
        _header_cache[path] = re.sub(r"//[^\n]*|/\*.*?\*/", "", text, flags=re.S)
    return _header_cache[path]


def cpp_default(path, name):
    """Default value of a property declared in a header (number, bool, or a pair for vectors)."""
    match = re.search(r"\b%s\s*(?:=\s*([^;]+))?;" % re.escape(name), _header(path))
    if not match or match.group(1) is None:
        raise KeyError("%s has no default for %s" % (path, name))
    return parse_value(match.group(1))


def cpp_assigned(path, name):
    """Value given to an inherited property in a constructor (`Name = 4.f;`)."""
    match = re.search(r"\b%s\s*=\s*([^;]+);" % re.escape(name), _header(path))
    if not match:
        raise KeyError("%s does not set %s" % (path, name))
    return parse_value(match.group(1))


def parse_value(text):
    text = text.strip()
    if text.lower() in ("true", "false"):
        return text.lower() == "true"
    numbers = re.findall(r"-?\d+(?:\.\d*)?|-?\.\d+", text)
    if not numbers:
        return text.strip('"')
    if re.fullmatch(r"-?[\d.]+f?", text):
        return float(numbers[0])
    if text.startswith(("FVector2D(", "FIntPoint(", "(X=")):
        return tuple(float(n) for n in numbers[-2:])
    return text


# --------------------------------------------------------------------------------------------
# DefaultGame.ini
# --------------------------------------------------------------------------------------------
class Ini:
    """Unreal ini: `Key=Value` keeps the last one, `+Key=Value` makes a list."""

    def __init__(self, path):
        self.sections = {}
        section = None
        for raw in Path(path).read_text(encoding="utf-8").splitlines():
            line = raw.strip()
            if not line or line.startswith(";"):
                continue
            if line.startswith("["):
                section = self.sections.setdefault(line.strip("[]"), {})
            elif "=" in line and section is not None:
                key, value = line.split("=", 1)
                if key.startswith("+"):
                    section.setdefault(key[1:], []).append(value)
                else:
                    section[key] = value

    def get(self, section, key, default=None):
        return self.sections.get(section, {}).get(key, default)

    def list(self, section, key):
        value = self.get(section, key, [])
        return value if isinstance(value, list) else [value]


def tags_in(text):
    """Every gameplay tag of an ini struct, in order."""
    return re.findall(r'TagName="([^"]+)"', text)


def field(text, name, default=None):
    """`Name=value` inside an ini struct, up to the next comma at the same level."""
    match = re.search(r"[(,]%s=" % re.escape(name), text)
    if not match:
        return default
    depth, out = 0, []
    for char in text[match.end():]:
        if char == "(":
            depth += 1
        elif char == ")":
            if depth == 0:
                break
            depth -= 1
        elif char == "," and depth == 0:
            break
        out.append(char)
    return "".join(out)


class Settings:
    """A settings class: the ini value when there is one, else the C++ default."""

    def __init__(self, ini, section, header):
        self._ini, self._section, self._header_path = ini, section, header

    def __getattr__(self, name):
        text = self._ini.get(self._section, name)
        value = parse_value(text) if isinstance(text, str) else cpp_default(self._header_path, name)
        setattr(self, name, value)
        return value


# --------------------------------------------------------------------------------------------
# Content scripts
# --------------------------------------------------------------------------------------------
def _evaluate(node):
    """Literals, plus calls: v2(a, b) / unreal.Vector2D(a, b) give (a, b), any other call its arguments."""
    if isinstance(node, ast.Call):
        return tuple(_evaluate(a) for a in node.args)
    if isinstance(node, (ast.List, ast.Tuple)):
        return [_evaluate(e) for e in node.elts]
    if isinstance(node, ast.Dict):
        return {_evaluate(k): _evaluate(v) for k, v in zip(node.keys, node.values)}
    if isinstance(node, ast.Attribute):
        return node.attr
    if isinstance(node, ast.Name):
        return node.id
    try:
        return ast.literal_eval(node)
    except ValueError:
        return None


def script_table(script, name):
    """A module-level table of a content script."""
    for node in ast.parse((SCRIPTS / script).read_text(encoding="utf-8")).body:
        if isinstance(node, ast.Assign) and any(isinstance(t, ast.Name) and t.id == name for t in node.targets):
            return _evaluate(node.value)
    raise KeyError("%s has no table %s" % (script, name))


def script_dict_calls(script, name, shared):
    """A table whose rows hold `dict(COMMON, Key=value...)`; shared gives the COMMON dicts by name."""
    tree = ast.parse((SCRIPTS / script).read_text(encoding="utf-8"))
    rows = next(n.value for n in tree.body if isinstance(n, ast.Assign) and any(getattr(t, "id", "") == name for t in n.targets))
    found = []
    for row in rows.elts:
        out = {}
        for key, value in zip(row.keys, row.values):
            if isinstance(value, ast.Call) and getattr(value.func, "id", "") == "dict":
                out[_evaluate(key)] = dict(shared[value.args[0].id], **{k.arg: _evaluate(k.value) for k in value.keywords})
            else:
                out[_evaluate(key)] = _evaluate(value)
        found.append(out)
    return found


def script_props(script, variable):
    """The dict of `set_props(variable, {...})`."""
    for node in ast.walk(ast.parse((SCRIPTS / script).read_text(encoding="utf-8"))):
        if isinstance(node, ast.Call) and getattr(node.func, "id", "") == "set_props" and getattr(node.args[0], "id", "") == variable:
            return _evaluate(node.args[1])
    raise KeyError("%s sets no property on %s" % (script, variable))


def script_events(script):
    """Mission events of `event(mission, "Id", stages, base, [(effect, {...})], ...)`: base chance, keywords, effects."""
    events = {}
    for node in ast.walk(ast.parse((SCRIPTS / script).read_text(encoding="utf-8"))):
        if isinstance(node, ast.Call) and getattr(node.func, "id", "") == "event" and len(node.args) > 4:
            row = {k.arg: _evaluate(k.value) for k in node.keywords}
            row["base"] = _evaluate(node.args[3])
            for _name, props in _evaluate(node.args[4]):
                row.update(props)
            events[_evaluate(node.args[1])] = row
    return events


def script_asset(script, asset, function):
    """The property dict given to `function("asset", {...})`; the dict may be a variable."""
    tree = ast.parse((SCRIPTS / script).read_text(encoding="utf-8"))
    variables = {t.id: n.value for n in ast.walk(tree) if isinstance(n, ast.Assign)
                 for t in n.targets if isinstance(t, ast.Name)}
    for node in ast.walk(tree):
        if isinstance(node, ast.Call) and getattr(node.func, "id", "") == function and node.args \
                and getattr(node.args[0], "value", None) == asset:
            props = node.args[1]
            return _evaluate(variables[props.id] if isinstance(props, ast.Name) else props)
    raise KeyError("%s does not build %s" % (script, asset))


# --------------------------------------------------------------------------------------------
# Everything the simulation needs
# --------------------------------------------------------------------------------------------
class GameData:
    def __init__(self, ini_path=None):
        self.ini = Ini(ini_path or REPO / "Config" / "DefaultGame.ini")
        self._load_settings()
        self._load_dispatch()
        self._load_nests()
        self._load_growth()
        self._load_incidents()
        self._load_weather()
        self._load_apex()
        self._load_shortcuts()
        self._load_loot()
        self._load_weapons()
        self._load_creatures()
        self._load_campaign()
        self._load_relay()
        self._load_care()
        self._load_food()
        self._load_talents()

    def _settings(self, section, header):
        return Settings(self.ini, "/Script/" + section, header)

    def _load_settings(self):
        s = self._settings
        self.clock = s("GameplayCore.GameClockSettings", "GameplayCore/Source/GameplayCore/Public/Time/GameClockSettings.h")
        self.dispatch = s("Dispatch.DispatchSettings", "Dispatch/Source/Dispatch/Public/Dispatch/Core/DispatchSettings.h")
        self.repairs = s("DispatchShipWorldBridge.DispatchShipWorldBridge",
                         "DispatchShipWorldBridge/Source/DispatchShipWorldBridge/Public/DispatchShipWorldBridge.h")
        self.incidents = s("ShipWorld.ShipWorldSettings", "ShipWorld/Source/ShipWorld/Public/ShipWorldSettings.h")
        self.nests = s("CreatureNests.CreatureNestsSettings", "CreatureNests/Source/CreatureNests/Public/CreatureNestsSettings.h")
        self.nest_zone = s("CreatureNestsZoneBridge.CreatureNestsZoneBridge",
                           "CreatureNestsZoneBridge/Source/CreatureNestsZoneBridge/Public/CreatureNestsZoneBridge.h")
        self.nest_dispatch = s("CreatureNestsDispatchBridge.CreatureNestsDispatchBridge",
                               "CreatureNestsDispatchBridge/Source/CreatureNestsDispatchBridge/Public/CreatureNestsDispatchBridge.h")
        self.nest_ship = s("CreatureNestsShipWorldBridge.CreatureNestsShipWorldBridge",
                           "CreatureNestsShipWorldBridge/Source/CreatureNestsShipWorldBridge/Public/CreatureNestsShipWorldBridge.h")
        self.nest_growth = s("CreatureNestsGrowthBridge.CreatureNestsGrowthSettings",
                             "CreatureNestsGrowthBridge/Source/CreatureNestsGrowthBridge/Public/CreatureNestsGrowthBridge.h")
        self.growth = s("OrganicGrowth.OrganicGrowthSettings", "OrganicGrowth/Source/OrganicGrowth/Public/OrganicGrowthSettings.h")
        self.weather = s("PlanetWeather.PlanetWeatherSettings", "PlanetWeather/Source/PlanetWeather/Public/PlanetWeatherSettings.h")
        self.zone_settings = s("ZoneResources.ZoneResourceSettings", "ZoneResources/Source/ZoneResources/Public/ZoneResourceSettings.h")
        self.growth_zone = s("OrganicGrowthZoneBridge.OrganicGrowthZoneSettings",
                             "OrganicGrowthZoneBridge/Source/OrganicGrowthZoneBridge/Public/OrganicGrowthZoneBridge.h")
        self.pick_among_best = int(cpp_default("DispatchZoneBridge/Source/DispatchZoneBridge/Public/DispatchZoneResourcesService.h", "PickAmongBest"))
        self.meal_ration = cpp_default("CrewMoments/Source/CrewMoments/Public/CrewMomentActivity.h", "AmountPerPerson")
        self.hours_lost = cpp_default("PlayerRecovery/Source/PlayerRecovery/Public/RecoveryComponent.h", "HoursLost")
        self.hunger_per_hour = cpp_assigned("NeedsSystem/Source/NeedsSystem/Private/HungerComponent.cpp", "DecayPerGameHour")
        self.ration_hunger = cpp_default("NeedsConsumables/Source/NeedsConsumables/Public/HungerEffect.h", "HungerAmount")
        self.starving_per_hour = cpp_default("NeedsCombat/Source/NeedsCombat/Public/NeedHealthEffectComponent.h", "HealthPerGameHour")

    def _load_talents(self):
        script = "crew_talents_content.py"
        self.talent_settings = self._settings("CrewTalents.CrewTalentsSettings", "CrewTalents/Source/CrewTalents/Public/CrewTalentsSettings.h")
        self.talent_dispatch = self._settings("CrewTalentsDispatchBridge.CrewTalentsDispatchSettings",
                                              "CrewTalentsDispatchBridge/Source/CrewTalentsDispatchBridge/Public/CrewTalentsDispatchBridge.h")
        self.rescue_bond = cpp_default("CrewTalentsPlayerRecoveryBridge/Source/CrewTalentsPlayerRecoveryBridge/Public/"
                                       "CrewTalentsPlayerRecoveryBridge.h", "RescueBond")
        self.repair_xp = cpp_default("CrewTalentsRepairBridge/Source/CrewTalentsRepairBridge/Public/CrewTalentsRepairBridge.h", "ExperiencePerRepair")
        self.mission_xp = cpp_default("Dispatch/Source/Dispatch/Public/Dispatch/Missions/DispatchMissionDefinition.h", "experience")
        book = {ident: {"id": ident, "kind": kind, "where": frozenset(where), "chance": chance, "own": own, "others": others, "days": days}
                for ident, _name, _desc, kind, where, chance, own, others, days in script_table(script, "TALENTS")}
        self.talent_members = {member: [book[t] for t in talents] for member, talents in script_table(script, "MEMBERS")}
        self.talent_injuries = [t for t in book.values() if t["kind"] == "INJURY"]
        self.talent_bonds = {frozenset((a, b)): value for a, b, value in script_table(script, "BONDS")}

    def _load_dispatch(self):
        script = "dispatch_content.py"
        self.zones = {}
        for tag, name, _desc, traits, travel, danger, known, stocks in script_table(script, "ZONES"):
            self.zones[tag] = {"name": name, "traits": {t.rsplit(".", 1)[1] for t in traits}, "travel": travel,
                               "danger": danger, "known": known, "stocks": {r: (i, m, g) for r, i, m, g in stocks}}
        self.gear = {}
        for name, _display, _tag, bonus, success, protection, combat, carry, wear, wear_fight, brk in script_table(script, "GEAR"):
            self.gear[name] = {"skills": bonus, "success": success, "protection": protection, "combat": combat,
                               "carry": carry, "wear": wear, "wear_fight": wear_fight, "break": brk}
        self.crew = []
        for _asset, agent, _name, _role, _bio, skills, traits, carry, tough, composure, gear, at_start in script_table(script, "CREW"):
            self.crew.append({"id": agent, "skills": skills, "traits": {t.rsplit(".", 1)[1] for t in traits}, "carry": carry,
                              "tough": tough, "composure": composure, "gear": gear, "at_start": at_start})
        self.missions = {}
        for name, _title, _desc, mission_type, haul, preference, skills, agents, base, extra in script_table(script, "MISSIONS"):
            self.missions[name] = {"type": mission_type, "skills": skills, "agents": tuple(agents), "base": base, "haul": haul, "preference": preference,
                                   "min_day": extra.get("minDay", 1), "weight": extra.get("offerWeight", 1.0), "work": (20.0, 40.0)}
        for name, _title, zone, _desc in script_table(script, "EXPLORATIONS"):
            self.missions[name] = {"type": "Dispatch.Mission.Explore", "skills": {"Science": 0.4, "Security": 0.3, "Combat": 0.3}, "agents": (1, 2), "base": 0.65,
                                   "zone": zone, "discovers": zone, "once": True, "min_day": 1, "weight": 0.6, "work": (20.0, 40.0)}
        # Built outside the tables of the script: keep these two in sync by hand.
        self.missions["DA_DM_Survivants"] = {"type": "Dispatch.Mission.Rescue", "skills": {"Diplomacy": 0.4, "Medical": 0.3, "Combat": 0.3}, "agents": (1, 3), "base": 0.7,
                                             "zone": "Zone.Passenger.Suites", "survivors": True, "min_day": 2, "weight": 0.8, "work": (20.0, 40.0)}
        for name, _title, _desc, skills, agents, base in script_table(script, "REPAIRS"):
            self.missions[name] = {"type": "Dispatch.Mission.Repair", "skills": skills, "agents": tuple(agents), "base": base, "script": True, "work": (25.0, 50.0)}
        for name, _title, _desc, haul, skills, agents, base in script_table(script, "FARMING"):
            self.missions[name] = {"type": "Dispatch.Mission.Scavenge" if haul else "Dispatch.Mission.Repair", "skills": skills, "agents": tuple(agents), "base": base, "script": True, "work": (25.0, 50.0)}
            if haul:
                self.missions[name].update(haul=haul, preference="NEAREST")
        self.missions["DA_DM_Purge_Nids"] = {"type": "Dispatch.Mission.Repair", "skills": {"Combat": 0.5, "Engineering": 0.3, "Security": 0.2}, "agents": (2, 3), "base": 0.65,
                                             "script": True, "purge": True, "work": (30.0, 60.0)}

        self.events = script_events(script)
        header = "Dispatch/Source/Dispatch/Public/Dispatch/Missions/DispatchMissionEvent.h"
        self.event_defaults = {"difficulty": cpp_default(header, "ChancePerDifficultyPoint"), "danger": cpp_default(header, "ChancePerZoneDanger")}

        section = "/Script/Dispatch.DispatchSettings"
        self.stockpile = {t: float(v) for t, v in re.findall(r'TagName="([^"]+)"\),\s*([\d.]+)', self.ini.get(section, "StartingStockpile"))}
        self.armory = []
        for line in self.ini.list(section, "StartingArmory"):
            self.armory += [(field(line, "Item").strip('"').rsplit(".", 1)[1], float(field(line, "Condition01")))] * int(field(line, "Count"))
        rule = self.ini.list(section, "UpkeepRules")[0]
        self.upkeep = {k: float(field(rule, k)) for k in ("PerAgentPerDay", "HealthLossPerDayIfShort", "StressGainPerDayIfShort", "LowSupplyDays")}
        self.repair_rules = []
        for line in self.ini.list("/Script/DispatchShipWorldBridge.DispatchShipWorldBridge", "RepairRules"):
            self.repair_rules.append((tags_in(line)[0], field(line, "Mission").strip('"').rsplit(".", 1)[1],
                                      SEVERITY[field(line, "MinSeverity")]))

    def _load_nests(self):
        script, section = "creature_nests_content.py", "/Script/CreatureNests.CreatureNestsSettings"
        self.nest_kinds = {"DA_Nest_Spores": script_asset(script, "DA_Nest_Spores", "make_definition"),
                           "DA_Nest_Couvee": script_asset(script, "DA_Nest_Couvee", "make_definition")}
        for kind in self.nest_kinds.values():
            kind["fire"] = dict(kind["resistances"])["Nest.Damage.Fire"]
            kind["light"] = dict(kind["resistances"])["Nest.Damage.Light"]
        self.starting_nests = []
        for line in self.ini.list(section, "StartingNests"):
            self.starting_nests.append((field(line, "Definition").strip('"').rsplit(".", 1)[1], tags_in(line)[0], float(field(line, "Growth"))))
        self.nest_links = {}
        for line in self.ini.list(section, "ZoneLinks"):
            a, b = tags_in(line)
            self.nest_links.setdefault(a, []).append(b)
            self.nest_links.setdefault(b, []).append(a)
        self.nest_drain = [(tags_in(l)[0], float(field(l, "PerPressurePerDay")))
                           for l in self.ini.list("/Script/CreatureNestsZoneBridge.CreatureNestsZoneBridge", "DrainRules")]

    def _load_growth(self):
        section = "/Script/OrganicGrowth.OrganicGrowthSettings"
        self.areas, self.growth_links = {}, {}
        for line in self.ini.list(section, "Areas"):
            tags = tags_in(line)
            self.areas[tags[0]] = {"rate": float(field(line, "RateMultiplier")), "max": float(field(line, "MaxLevel")),
                                   "start": float(field(line, "StartLevel"))}
            for other in tags[1:]:
                self.growth_links.setdefault(tags[0], []).append(other)
                self.growth_links.setdefault(other, []).append(tags[0])
        for area in self.growth_links:
            self.areas.setdefault(area, {"rate": 1.0, "max": 1.0, "start": 0.0})
        self.hearts = [tags_in(l)[0] for l in self.ini.list(section, "StartingHearts")]
        self.growth_ship = self._settings("OrganicGrowthShipWorldBridge.OrganicGrowthShipWorldSettings",
                                          "OrganicGrowthShipWorldBridge/Source/OrganicGrowthShipWorldBridge/Public/OrganicGrowthShipWorldBridge.h")
        # What the growth spoils in the zone stocks: the ini list replaces the one built in C++.
        zone_section = "/Script/OrganicGrowthZoneBridge.OrganicGrowthZoneSettings"
        rules = self.ini.list(zone_section, "SpoilRules")
        if rules:
            self.spoil = [(tags_in(l)[0], float(field(l, "UnitsPerHourAtFull"))) for l in rules]
        else:
            code = (PLUGINS / "OrganicGrowthZoneBridge/Source/OrganicGrowthZoneBridge/Private/OrganicGrowthZoneBridge.cpp").read_text(encoding="utf-8")
            self.spoil = list(zip(("Resource.Food", "Resource.Medical", "Resource.Parts"),
                                  (float(v) for v in re.findall(r"UnitsPerHourAtFull = ([\d.]+)f", code))))

    def _load_incidents(self):
        section = "/Script/ShipWorld.ShipWorldSettings"
        self.incident_kinds = {}
        if (SCRIPTS / "incidents_content.py").exists():
            for row in script_table("incidents_content.py", "INCIDENTS"):
                stages = [dict(st, severity=SEVERITY[st["severity"]]) for st in row.get("escalation", ())]
                self.incident_kinds[row["asset"]] = dict(row, severity=SEVERITY[row["severity"]], escalation=stages)
        for asset, variable in (("DA_Incident_WeatherSurge", "surge"), ("DA_Incident_HullImpact", "breach")):
            props = script_props("planet_weather_setup.py", variable)
            self.incident_kinds.setdefault(asset, {
                "asset": asset, "tag": props["incident_tag"][0], "severity": SEVERITY[props["initial_severity"].title()],
                "systems": [t.rsplit(".", 1)[1] for t in props["affected_systems"]], "escalation": []})
        surge = script_props("planet_weather_setup.py", "surge_stage")
        self.incident_kinds["DA_Incident_WeatherSurge"]["escalation"] = [
            {"after": surge["after_seconds"], "severity": SEVERITY[surge["severity"].title()]}]
        gravity = script_props("zero_gravity_setup.py", "stage")
        self.incident_kinds["DA_Incident_GravityFailure"] = {
            "asset": "DA_Incident_GravityFailure", "tag": "Incident.Gravity", "severity": 0, "systems": ["Gravity"],
            "escalation": [{"after": gravity["after_seconds"], "severity": SEVERITY[gravity["severity"].title()]}]}
        self.neighbours = {tags_in(l)[0]: tags_in(l)[1:] for l in self.ini.list(section, "Zones")}
        self.random_incidents = []
        for line in self.ini.list(section, "RandomIncidents"):
            self.random_incidents.append({"kind": field(line, "Definition").strip('"').rsplit(".", 1)[1], "zones": tags_in(line),
                                          "weight": float(field(line, "Weight", "1")), "from_day": int(field(line, "FromDay", "1"))})
        cut = self.ini.get(section, "PowerCutDefinition")
        self.power_cut = cut.strip('"').rsplit(".", 1)[1] if cut else None

    def _load_weather(self):
        self.weather_events = {asset: props for asset, props in script_table("planet_weather_setup.py", "EVENTS")}
        self.weather_incidents = []
        for line in self.ini.list("/Script/PlanetWeatherShipWorldBridge.PlanetWeatherShipWorldSettings", "IncidentRules"):
            tags = tags_in(line)
            self.weather_incidents.append({"weather": tags[0].rsplit(".", 1)[1], "zones": tags[1:], "chance": float(field(line, "Chance")),
                                           "kind": field(line, "Incident").strip('"').rsplit(".", 1)[1]})

    def _load_apex(self):
        """La Veilleuse: her definition asset keeps the C++ defaults (apex_creature_setup.py)."""
        s, section = self._settings, "ApexCreature.ApexCreatureSettings"
        self.apex_settings = s(section, "ApexCreature/Source/ApexCreature/Public/ApexCreatureSettings.h")
        self.apex = s("ApexCreature.ApexCreatureDefinition", "ApexCreature/Source/ApexCreature/Public/ApexCreatureDefinition.h")

        def bridge(name):
            return s("%s.%s" % (name, name), "{0}/Source/{0}/Public/{0}.h".format(name))
        self.apex_ship, self.apex_zone = bridge("ApexCreatureShipWorldBridge"), bridge("ApexCreatureZoneBridge")
        self.apex_dispatch, self.apex_nests = bridge("ApexCreatureDispatchBridge"), bridge("ApexCreatureNestsBridge")
        self.apex_growth = bridge("ApexCreatureGrowthBridge")
        self.apex_safe = tags_in(self.ini.get("/Script/" + section, "SafeZones", ""))
        self.apex_links = {}
        for line in self.ini.list("/Script/" + section, "ZoneLinks"):
            a, b = tags_in(line)
            self.apex_links.setdefault(a, []).append(b)
            self.apex_links.setdefault(b, []).append(a)


    def _load_shortcuts(self):
        script = "shortcuts_content.py"
        self.home = script_table(script, "HOME")
        self.walks = [tuple(row) for row in script_table(script, "WALKS")]
        self.shortcuts = {tag: {"kind": kind, "from": a, "to": b, "minutes": minutes, "crew": crew}
                          for tag, kind, _name, a, b, minutes, crew, _links, _hint, _line in script_table(script, "SHORTCUTS")}
        self.shortcut_dispatch = self._settings("DispatchShortcutsBridge.DispatchShortcutsBridge",
                                                "DispatchShortcutsBridge/Source/DispatchShortcutsBridge/Public/DispatchShortcutsBridge.h")

    def _load_loot(self):
        """What a container can hold: item -> stock, units per item, weight, quantity, containers, traits (ZoneLootBridge)."""
        self.loot = {}

        def add(item, kind, stock, units, weight, low, high, containers, traits):
            self.loot[item] = {"kind": kind, "stock": stock, "units": units, "weight": weight, "count": (low, high),
                               "containers": set(containers), "traits": {t.rsplit(".", 1)[1] for t in traits}}
        # The path is an expression (ITEM_DIR + "/DA_Item_X"): read from the text, in the same order.
        code = (SCRIPTS / "dispatch_supplies_content.py").read_text(encoding="utf-8")
        names = re.findall(r'^    \(ITEM_DIR \+ "/DA_Item_(\w+)"', code, re.M)
        rows = script_table("dispatch_supplies_content.py", "SUPPLIES")
        assert len(names) == len(rows), "SUPPLIES: one item path per line"
        for name, (_path, stock, (weight, most, containers)) in zip(names, rows):
            add(name, "supply", stock, 1.0, weight, 1, most, containers, ())
        for row in script_table("dispatch_supplies_content.py", "CREW_GEAR"):
            name, skills, protection, combat, wear, wear_fight, brk, (stock, weight, containers) = row[0], *row[4:]
            add(name, "crew_gear", stock, 1.0, weight, 1, 1, containers, ())
            self.gear[name] = {"skills": {k.title(): v for k, v in skills.items()}, "success": 0.0, "protection": protection,
                               "combat": combat, "carry": 0, "wear": wear, "wear_fight": wear_fight, "break": brk}
        for key, _name, _desc, _rarity, _stack, _sell, loot, _stock in script_table("upgrades_content.py", "MATERIAL_TABLE"):
            if loot:
                add(key, "material", loot[0], 1.0, *loot[1:])
        for key, _name, _desc, _schematics, (stock, weight, containers) in script_table("upgrades_content.py", "PLAN_TABLE"):
            add(key, "plan", stock, 1.0, weight, 1, 1, containers, ())
        for key, _tag, _name, _desc, _stack, _price, units, stock, weight, low, high, containers, traits in script_table("weapons_content.py", "AMMO_TABLE"):
            add(key, "ammo", stock, units, weight, low, high, containers, traits)
        header = "LootSystem/Source/LootSystem/Public/LootContainer.h"
        self.container_rolls = tuple(int(v) for v in cpp_default(header, "ZoneRolls"))
        self.container_empty = cpp_default(header, "EmptyChance")
        self.loot_min_weight = cpp_default("ZoneLootBridge/Source/ZoneLootBridge/Public/ZoneLootBridge.h", "MinWeightScale")

    def _load_weapons(self):
        script, header = "weapons_content.py", "WeaponSystem/Source/WeaponSystem/Public/Weapons/Data/WeaponData.h"
        common = {"BaseDamage", "AttackRate", "ReloadTime", "MaxDurability", "WearPerAttack", "JamThreshold", "MaxJamChance",
                  "JamClearTime", "WornDamageShare", "BrokenDamageShare", "ProjectilesPerShot", "BurstCount", "ChargeTime"}
        defaults = {name: cpp_default(header, name) for name in common}
        shared = {"COMMON_MELEE": script_table(script, "COMMON_MELEE"), "COMMON_RANGED": script_table(script, "COMMON_RANGED")}
        self.weapons = {}
        for row in script_dict_calls(script, "WEAPON_TABLE", shared):
            stats = dict(defaults, **row["data"])
            stats["kinds"], stats["ammo"] = row["kinds"], row.get("ammo")
            self.weapons[row["key"]] = stats
            stock, units, weight, containers, traits = row["loot"]
            self.loot[row["key"]] = {"kind": "weapon", "stock": stock, "units": units, "weight": weight, "count": (1, 1),
                                     "containers": set(containers), "traits": {t.rsplit(".", 1)[1] for t in traits}}
            skills, combat, wear, wear_fight, brk = row["gear"]
            self.gear[row["key"]] = {"skills": skills, "success": 0.0, "protection": 0.0, "combat": combat, "carry": 0,
                                     "wear": wear, "wear_fight": wear_fight, "break": brk}
        self.quirks = [{"weight": weight, "melee": melee, "ranged": ranged, "stats": stats}
                       for _key, _name, weight, melee, ranged, stats in script_table(script, "QUIRK_TABLE")]
        # Written in build_weapon_item, outside any table.
        code = (SCRIPTS / script).read_text(encoding="utf-8")
        melee, ranged = re.search(r'"ConditionRange", unreal\.Vector2D\(([^)]+)\) if melee else unreal\.Vector2D\(([^)]+)\)', code).groups()
        self.condition_range = {True: tuple(map(float, melee.split(","))), False: tuple(map(float, ranged.split(",")))}
        self.magazine_range = tuple(map(float, re.search(r'"MagazineRange", unreal\.Vector2D\(([^)]+)\)', code).group(1).split(",")))
        self.quirk_chance = float(re.search(r'"QuirkChance", ([\d.]+)', code).group(1))
        durability = "WeaponSystem/Source/WeaponSystem/Public/Weapons/Components/WeaponDurabilityComponent.h"
        self.patch = {"amount": next(r[8] if isinstance(r[8], float) else r[9] for r in script_table("upgrades_content.py", "RECIPE_TABLE")
                                     if r[0] == "DA_Rec_RepairWeapon"),
                      "cost": next(r[6] for r in script_table("upgrades_content.py", "RECIPE_TABLE") if r[0] == "DA_Rec_RepairWeapon"),
                      "ceiling_loss": cpp_default(durability, "CeilingLossPerPatch"), "min_ceiling": cpp_default(durability, "MinRepairCeiling")}

    def _load_creatures(self):
        """The ordinary creatures: their attack (creature_setup.py) and how they take hits (CreatureCombatBridge.cpp)."""
        header = "CreatureAI/Source/CreatureAI/Public/CreatureTypes.h"
        attack = {"damage": cpp_default(header, "Damage"), "windup_time": cpp_default(header, "WindupTime"),
                  "recovery_time": cpp_default(header, "RecoveryTime"), "cooldown": cpp_default(header, "Cooldown")}
        rule_header = "CreatureCombatBridge/Source/CreatureCombatBridge/Public/CreatureCombatBridge.h"
        rule = {k: cpp_default(rule_header, k) for k in ("StaggerDamage", "StaggerTime", "StaggerCooldown", "FleeHealth01")}
        code = _header("CreatureCombatBridge/Source/CreatureCombatBridge/Private/CreatureCombatBridge.cpp")
        tree = ast.parse((SCRIPTS / "creature_setup.py").read_text(encoding="utf-8"))
        self.creatures = {}
        for name in ("Lightbound", "Stalker", "Listener", "Mimic"):
            build = next(n for n in tree.body if isinstance(n, ast.FunctionDef) and n.name == "build_" + name.lower())
            own = next((_evaluate(n.args[2]) for n in ast.walk(build) if isinstance(n, ast.Call) and getattr(n.func, "id", "") == "struct"
                        and _evaluate(n.args[1]) == "attack"), {})
            row = dict(attack, **own)
            row.update(rule)
            row["kinds"], row["frozen"] = {}, {}
            for prop, value in re.findall(r"\b%s\.(\w+) = ([^;]+);" % name, code):
                if prop in ("DamageKinds", "FrozenDamageKinds"):
                    pairs = {k: float(v) for k, v in re.findall(r"\{(\w+), ([\d.]+)f?\}", value)}
                    row["kinds" if prop == "DamageKinds" else "frozen"] = pairs
                else:
                    row[prop] = parse_value(value)
            self.creatures[name] = row

    def _load_campaign(self):
        for row in script_table("campaign_content.py", "INCIDENTS"):
            stages = [dict(st, severity=SEVERITY[st["severity"]]) for st in row.get("escalation", ())]
            self.incident_kinds[row["asset"]] = dict(row, severity=SEVERITY[row["severity"]], escalation=stages)
        self.campaign_hold = self._settings("MissionCampaignShipWorldBridge.MissionCampaignIncidentSettings",
                                            "MissionCampaignShipWorldBridge/Source/MissionCampaignShipWorldBridge/Public/MissionCampaignShipWorldBridge.h").HoldRandomIncidentsAt
        self.campaign_on = True

    def _load_relay(self):
        """The Officer, met by the Dispatch once down, and what being down costs."""
        code = (SCRIPTS / "dispatch_content.py").read_text(encoding="utf-8")
        body = code[code.index("def build_player_profile"):]
        skills = ast.literal_eval(re.search(r'"SkillRatings10", \{skill\(k\): v for k, v in (\{[^}]*\})', body).group(1))
        number = lambda name: float(re.search(r'"%s", ([\d.]+)' % name, body).group(1))
        self.officer = {"id": "Officer", "skills": skills, "traits": set(), "carry": number("CarryCapacity"), "tough": number("Toughness01"),
                        "composure": number("Composure01"), "gear": [], "at_start": False}
        self.relay_on = parse_value(self.ini.get("/Script/PlayerRecovery.PlayerRecoverySettings", "bCrewRelayEnabled", "True"))
        self.relay_min_health = cpp_default("RecoveryCombat/Source/RecoveryCombat/Public/CrewRelayHealth.h", "MinHealth01")
        self.wake_health = cpp_default("RecoveryCombat/Source/RecoveryCombat/Public/DeathBehaviorRecover.h", "RecoveredHealthPercent")
        self.carry_speed = cpp_default("PlayerRecovery/Source/PlayerRecovery/Public/BodyCarrierComponent.h", "CarrySpeedMultiplier")
        self.saved_health = self._settings("DispatchPlayerRecovery.DispatchPlayerRecoverySettings",
                                           "DispatchPlayerRecovery/Source/DispatchPlayerRecovery/Public/DispatchPlayerRecoverySettings.h").RecoveredHealth01

    def _load_food(self):
        """The farm, what goes bad, the portions and the hunger of the crew."""
        s = self._settings
        self.hydro = s("Hydroponics.HydroponicsSettings", "Hydroponics/Source/Hydroponics/Public/HydroponicsSettings.h")
        self.hydro_ship = s("HydroponicsShipWorldBridge.HydroponicsShipWorldSettings", None)
        self.hydro_growth = s("HydroponicsGrowthBridge.HydroponicsGrowthSettings",
                              "HydroponicsGrowthBridge/Source/HydroponicsGrowthBridge/Public/HydroponicsGrowthBridge.h")
        self.hydro_dispatch = s("HydroponicsDispatchBridge.HydroponicsDispatchSettings",
                                "HydroponicsDispatchBridge/Source/HydroponicsDispatchBridge/Public/HydroponicsDispatchBridge.h")
        self.provisions = s("Provisions.ProvisionsSettings", "Provisions/Source/Provisions/Public/ProvisionsSettings.h")
        self.provisions_dispatch = s("ProvisionsDispatchBridge.ProvisionsDispatchSettings",
                                     "ProvisionsDispatchBridge/Source/ProvisionsDispatchBridge/Public/ProvisionsDispatchBridge.h")
        section = "/Script/Hydroponics.HydroponicsSettings"
        self.crops = {}
        for line in self.ini.list(section, "Crops"):
            self.crops[field(line, "Id").strip('"')] = dict(
                {k: float(field(line, k)) for k in ("Yield", "GrowHours", "RipeHours", "Appetite")}, produce=tags_in(line)[0])
        self.farms = []
        for line in self.ini.list(section, "Farms"):
            self.farms.append({"zone": tags_in(line)[0], "beds": int(field(line, "Beds")), "running": field(line, "bRunningAtStart") == "True",
                               "crop": field(line, "StartCrop").strip('"'), "water": float(field(line, "StartWater01")),
                               "nutrients": float(field(line, "StartNutrients01"))})
        self.food_on = True
        section = "/Script/Provisions.ProvisionsSettings"
        self.food_spoil = [(tags_in(line)[0], tags_in(line)[1], float(field(line, "LossPerDayCold")), float(field(line, "LossPerDayWarm")),
                            float(field(line, "BecomesRatio"))) for line in self.ini.list(section, "SpoilRules")]
        self.cold_zones, self.never_spoils = tags_in(self.ini.get(section, "ColdZones", "")), tags_in(self.ini.get(section, "IgnoredZones", ""))
        self.store_zone = tags_in(self.ini.get("/Script/ProvisionsDispatchBridge.ProvisionsDispatchSettings", "StoreZone", ""))[0]
        # Damage of the C++ constructor of UHydroponicsShipWorldSettings.
        code = (PLUGINS / "HydroponicsShipWorldBridge/Source/HydroponicsShipWorldBridge/Private/HydroponicsShipWorldBridge.cpp").read_text(encoding="utf-8")
        damage = [float(x) for x in re.findall(r"CropDamage = ([\d.]+)f", code)]
        self.crop_damage = {"Incident.Fire": damage[0], "Incident.HullBreach": damage[1]}
        # food_content.py: hunger given by each food of the player.
        self.meals = {"Ration": self.ration_hunger, "SpoiledRation": cpp_assigned("NeedsConsumables/Source/NeedsConsumables/Private/SpoiledFoodEffect.cpp", "HungerAmount")}
        for item, _name, _desc, _stack, _effect, values in script_table("food_content.py", "FOODS"):
            if values:
                self.meals[item[len("DA_Item_"):]] = values["HungerAmount"]

    def _load_care(self):
        """The automatic pharmacy of the infirmary: with the medkits, the only thing that heals the player."""
        # DA_Item_Medkit uses DA_Health, whose asset stores no amount: it follows the default of the class.
        self.medkit_health = cpp_default("../Source/Millionnaires/Public/ConsumableEffect/HealthEffect.h", "HealthAmount")
        self.medkit_units = self.loot["Medkit"]["units"]
        code = (SCRIPTS / "service_setup.py").read_text(encoding="utf-8")
        body = code[code.index("def build_pharmacy"):]
        body = body[:body.index("\ndef ") if "\ndef " in body[1:] else body.index("\nPROFILES")]
        uses, health = re.search(r"max_uses=(-?\d+)", body), re.search(r'"DA_ServiceCare".*?"health_amount": ([\d.]+)', code)
        self.care = {"zone": "Zone.Medbay.Pharmacy", "health": float(health.group(1)),
                     "cost": float(re.search(r'"Resource.Medical", ([\d.]+)', body).group(1)),
                     "cooldown": float(re.search(r"cooldown=([\d.]+)", body).group(1)),
                     "uses": int(uses.group(1)) if uses else -1}   # -1: as long as there are medicines


SEVERITY = {"Minor": 0, "Major": 1, "Critical": 2}
