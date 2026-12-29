"""Jobs, talents, fears, experience, injuries and bonds: same rules as CrewTalentsSubsystem.cpp and its
Dispatch bridge. The tables come from Content/Python/crew_talents_content.py. Without them everybody is the same."""
from collections import Counter

STRONG, WEAK = ("JOB", "TALENT"), ("FLAW", "FEAR")
ALONE, TEAM = "Crew.Context.Alone", "Crew.Context.Team"


class CrewTalents:
    def __init__(self, data):
        self.d, self.s = data, data.talent_settings
        self.xp, self.learnt, self.injuries = Counter(), Counter(), {}

    # ---- what they are -----------------------------------------------------------------------
    def talents(self, member):
        own = self.d.talent_members.get(member, ())
        hurt = self.injuries.get(member)
        return [*own, *(t for t, _days in hurt)] if hurt else own

    def level(self, member):
        return min(self.s.MaxLevel, 1 + int(self.xp[member] // self.s.ExperiencePerLevel))

    def strength(self, talent, level):
        if talent["kind"] in STRONG:
            return 1.0 + self.s.TalentGainPerLevel * (level - 1)
        if talent["kind"] in WEAK:
            return max(0.0, 1.0 - self.s.FlawReliefPerLevel * (level - 1))
        return 1.0

    def _product(self, member, stat, where, key):
        result, level = 1.0, self.level(member)
        for t in self.talents(member):
            if stat in t[key] and (not t["where"] or t["where"] & where):
                result *= max(0.05, 1.0 + (t[key][stat] - 1.0) * self.strength(t, level))
        return result

    def stat(self, member, stat, where=frozenset()):
        return self._product(member, stat, where, "own")

    def stat_in_team(self, member, stat, where, team):
        where = where | {TEAM if len(team) > 1 else ALONE}
        result = self.stat(member, stat, where)
        for other in team:
            if other != member:
                result *= self._product(other, stat, where, "others")
        return result

    # ---- teams -------------------------------------------------------------------------------
    def bond(self, a, b):
        key = frozenset((a, b))
        return min(1.0, max(-1.0, self.d.talent_bonds.get(key, 0.0) + self.learnt[key]))

    def add_bond(self, a, b, delta):
        before = self.bond(a, b)
        if a != b:
            self.learnt[frozenset((a, b))] += min(1.0, max(-1.0, before + delta)) - before

    def chance(self, team, where):
        where = where | {TEAM if len(team) > 1 else ALONE}
        value = 0.0
        for member in team:
            level = self.level(member)
            value += sum(t["chance"] * self.strength(t, level) for t in self.talents(member)
                         if t["chance"] and (not t["where"] or t["where"] & where))
        for i, a in enumerate(team):
            for b in team[i + 1:]:
                bond = self.bond(a, b)
                if abs(bond) >= self.s.BondFrom:
                    value += bond * self.s.BondChance01
        return value

    def duration(self, stage, team, where):
        if not team or not self.d.talent_members:
            return 1.0
        if stage == "Work":
            value = len(team) / max(0.05, sum(self.stat_in_team(a, "WorkSpeed", where, team) for a in team))
        else:
            speeds = [self.stat_in_team(a, "TravelSpeed", where, team) for a in team]
            value = 2.0 / max(0.05, max(speeds) + min(speeds))
        return min(4.0, max(0.25, value))

    # ---- what happens to them ----------------------------------------------------------------
    def add_xp(self, member, amount):
        """True when they get better."""
        if not self.talents(member):
            return False
        before = self.level(member)
        self.xp[member] += amount
        return self.level(member) > before

    def injure(self, member, rng):
        has = self.injuries.setdefault(member, [])
        possible = [t for t in self.d.talent_injuries if all(t is not h[0] for h in has)]
        if possible:
            picked = rng.choice(possible)
            has.append([picked, picked["days"]])
        return bool(possible)

    def pass_days(self, days):
        for member, has in self.injuries.items():
            for injury in has:
                injury[1] -= days
            self.injuries[member] = [i for i in has if i[1] > 0]
