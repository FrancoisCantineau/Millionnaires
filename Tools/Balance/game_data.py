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
        self.hunger_per_hour = cpp_default("NeedsSystem/Source/NeedsSystem/Public/NeedComponent.h", "DecayPerGameHour")
        self.starving_per_hour = cpp_default("NeedsCombat/Source/NeedsCombat/Public/NeedHealthEffectComponent.h", "HealthPerGameHour")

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
        for name, _title, _desc, _type, haul, preference, skills, agents, base, extra in script_table(script, "MISSIONS"):
            self.missions[name] = {"skills": skills, "agents": tuple(agents), "base": base, "haul": haul, "preference": preference,
                                   "min_day": extra.get("minDay", 1), "weight": extra.get("offerWeight", 1.0), "work": (20.0, 40.0)}
        for name, _title, zone, _desc in script_table(script, "EXPLORATIONS"):
            self.missions[name] = {"skills": {"Science": 0.4, "Security": 0.3, "Combat": 0.3}, "agents": (1, 2), "base": 0.65,
                                   "zone": zone, "discovers": zone, "once": True, "min_day": 1, "weight": 0.6, "work": (20.0, 40.0)}
        # Built outside the tables of the script: keep these two in sync by hand.
        self.missions["DA_DM_Survivants"] = {"skills": {"Diplomacy": 0.4, "Medical": 0.3, "Combat": 0.3}, "agents": (1, 3), "base": 0.7,
                                             "zone": "Zone.Passenger.Suites", "survivors": True, "min_day": 2, "weight": 0.8, "work": (20.0, 40.0)}
        for name, _title, _desc, skills, agents, base in script_table(script, "REPAIRS"):
            self.missions[name] = {"skills": skills, "agents": tuple(agents), "base": base, "script": True, "work": (25.0, 50.0)}
        self.missions["DA_DM_Purge_Nids"] = {"skills": {"Combat": 0.5, "Engineering": 0.3, "Security": 0.2}, "agents": (2, 3), "base": 0.6,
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


SEVERITY = {"Minor": 0, "Major": 1, "Critical": 2}
