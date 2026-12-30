"""Plays many whole games and says where the balance breaks.

    python3 Tools/Balance/run_balance.py                     # every profile, 40 games of 5 hours
    python3 Tools/Balance/run_balance.py --hours 8 --seeds 100 --profile equilibre
    python3 Tools/Balance/run_balance.py --ini old.ini       # another DefaultGame.ini, to compare
    python3 Tools/Balance/run_balance.py --trace 3 --profile equilibre   # what happens in game n°3
    python3 Tools/Balance/run_balance.py --without meteo     # what a system really changes
    python3 Tools/Balance/run_balance.py --check             # exit code 1 when a target is missed

These are simulated games, not the game: how a person plays is an assumption (profiles.py).
"""
import argparse
import json
import statistics
import sys
from multiprocessing import Pool

from game_data import GameData
from profiles import PROFILES
from ship_sim import STEP, Ship

# What the player notices. A stretch without any of them, longer than QUIET, is "empty".
QUIET = 300.0
NOTICED = {"incident", "escalated", "resolved", "agent_missing", "agent_dead", "agent_found", "zone_found", "nest_found",
           "nest_destroyed", "heart_killed", "weather", "hunger", "fight", "player_down", "growth_stage", "apex", "apex_met",
           "campaign_open", "campaign_lost", "campaign_relapse", "campaign_last_chance", "relay", "hid", "body_saved",
           "mission_success", "mission_partial", "mission_failure", "mission_wipeout"}
# Problems of the ship itself, whatever the player does.
PROBLEMS = {"campaign_open", "campaign_lost", "campaign_relapse", "incident", "escalated", "weather", "agent_missing", "agent_dead", "nest_found", "hunger", "growth_stage"}

_data = None


def _init(ini, without=None):
    global _data
    _data = GameData(ini)
    if without:
        SYSTEMS[without](_data)


def _no_nests(data):
    data.starting_nests, data.nests.MaxNests = [], 0


def _no_talents(data):
    data.talent_members, data.talent_bonds, data.talent_injuries, data.rescue_bond = {}, {}, [], 0.0
    data.talent_dispatch.BondOnSuccess = data.talent_dispatch.BondLossOnFailure = 0.0


def _no_growth(data):
    data.hearts = []
    for area in data.areas.values():
        area["start"] = 0.0


# Systems that --without can switch off, as if their plugin was disabled.
SYSTEMS = {
    "meteo": lambda data: data.weather_events.clear(),
    "nids": _no_nests,
    "vegetation": _no_growth,
    "veilleuse": lambda data: data.apex_links.clear(),
    "raccourcis": lambda data: data.shortcuts.clear(),
    "campagne": lambda data: setattr(data, "campaign_on", False),
    "releve": lambda data: setattr(data, "relay_on", False),
    "serres": lambda data: data.farms.clear(),
    "vivres": lambda data: setattr(data, "food_on", False),
    "talents": _no_talents,
    "hasard": lambda data: data.random_incidents.clear(),
}


def longest_gap(times, end):
    points = [0.0] + times + [end]
    return max(b - a for a, b in zip(points, points[1:]))


def quiet_share(times, end):
    points = [0.0] + times + [end]
    return sum(b - a for a, b in zip(points, points[1:]) if b - a > QUIET) / end


def play(job):
    profile, seed, hours = job
    ship = Ship(_data, PROFILES[profile], seed)
    end = hours * 3600.0
    samples = []
    while ship.elapsed < end:
        ship.step()
        if int(ship.elapsed / STEP) % 12 == 0:
            samples.append(sample(ship))
    end = ship.elapsed
    noticed = [t for t, k, _x in ship.log if k in NOTICED]
    problems = [t for t, k, _x in ship.log if k in PROBLEMS]
    last_hour = samples[-60:]
    result = {
        "calme_pct": 100 * quiet_share(noticed, end),
        "calme_max_min": longest_gap(noticed, end) / 60,
        "problemes_max_min": longest_gap(problems, end) / 60,
        "bloque_pct": 100 * statistics.mean(s["free"] == 0 for s in samples),
        "sans_equipage_fin_pct": 100 * statistics.mean(s["free"] == 0 for s in last_hour),
        "equipage_fin": samples[-1]["crew"], "perdus": ship.stats["agent_missing"] + ship.stats["agent_dead"],
        "retrouves": ship.stats["agent_found"], "morts": ship.stats["agent_dead"],
        "jours_vivres_fin": samples[-1]["days"], "faim_jours": ship.stats["hunger"],
        "vivres_zones_fin": ship.zone_food(), "vivres_rapportes": ship.stats["food_brought"],
        "vivres_vegetation": ship.food_lost["growth"], "vivres_nids": ship.food_lost["nests"],
        "vivres_avaries_reserves": ship.food_lost["stores"], "vivres_avaries_zones": ship.food_lost["zones"],
        "serre_relancee_pct": 100.0 * any(f.running for f in ship.farms.values()), "serre_pousse": ship.stats["farm_grown"],
        "serre_cueilli_joueur": ship.stats["farm_picked"], "serre_perdu": ship.stats["farm_wasted"], "serre_bacs_morts": ship.stats["farm_beds_lost"],
        "serre_entretiens_equipe": ship.stats["farm_tended"],
        "equipage_faim_jours": ship.stats["hungry_days"], "jours_frais": ship.stats["treats"],
        "stress_moy": statistics.mean(s["stress"] for s in samples), "danger_fin": samples[-1]["danger"],
        "danger_moy": statistics.mean(s["danger"] for s in samples),
        "incidents": ship.stats["incident"], "incidents_hasard": ship.stats["random_incidents"],
        "incidents_actifs_moy": statistics.mean(s["incidents"] for s in samples), "incidents_actifs_fin": samples[-1]["incidents"],
        "incidents_max": max(s["incidents"] for s in samples),
        "hasard_bloque": ship.stats["random_blocked"], "offres_bloquees": ship.stats["offers_blocked_full"],
        "repares_dispatch": ship.stats["resolved_by_dispatch"], "repares_joueur": ship.stats["resolved_by_player"],
        "missions": ship.stats["missions"], "reussite_pct": 100 * ship.stats["mission_success"] / max(1, ship.stats["missions"]),
        "sorties": ship.stats["outings"], "joueur_a_terre": ship.stats["player_down"],
        "rep_ouvertes": ship.stats["campaign_open"] + ship.stats["campaign_relapse"] + ship.stats["campaign_by_itself"],
        "rep_reussies": ship.stats["campaign_fixed"], "rep_bricolees": ship.stats["campaign_patched"], "rep_perdues": ship.stats["campaign_lost"],
        "rep_perdues_pct": 100 * ship.stats["campaign_lost"] / max(1, len(ship.campaign.ended) if ship.campaign else 0),
        "rep_par_joueur": ship.stats["missions_fps"], "releves": ship.stats["relay"], "corps_sauves": ship.stats["body_saved"],
        "raccourcis": ship.stats["shortcuts"],
        "rations_mangees": ship.stats["player_rations"], "affame_min": ship.stats["player_starving_s"] / 60,
        "combats": ship.stats["fight"], "esquives": ship.stats["hid"], "combats_mains_nues": ship.stats["fights_bare"],
        "combats_mains_nues_pct": 100 * ship.stats["fights_bare"] / max(1, ship.stats["fight"]),
        "combats_melee": ship.stats["fights_melee"], "combats_arme_a_feu": ship.stats["fights_gun"], "balles": ship.stats["rounds_fired"],
        "armes_trouvees": ship.stats["weapons_found"], "rafistolages": ship.stats["patches"], "enrayages": ship.player.jams,
        "chute_par_combat_pct": 100 * ship.stats["player_down"] / max(1, ship.stats["fight"]),
        "nids_fin": len(ship.nests), "engloutis_fin": sum(v >= 0.8 for v in ship.level.values()),
        "envahis_fin": sum(v >= 0.5 for v in ship.level.values()), "meteo": ship.stats["weather"],
        "veilleuse_visites": sum(k == "apex" and x.startswith("awake") for _t, k, x in ship.log), "veilleuse_rencontres": ship.stats["apex_met"],
        "veilleuse_touche": ship.stats["apex_caught"], "veilleuse_coupures": ship.stats["apex_blackouts"],
        "veilleuse_nids": ship.stats["apex_nests"], "veilleuse_equipes": ship.stats["apex_teams"],
        "medicaments": ship.stats["medical_used"], "paniques": ship.stats["panics"], "fuites": ship.stats["fled"],
        "materiel_casse": ship.stats["gear_broken"], "repos": ship.stats["rests"], "repas": ship.stats["meals"],
        "ecart_choix_pts": 100 * ship.stats["choice"] / max(1, ship.stats["missions"]), "blessures": ship.stats["injuries"],
        "niveau_equipage": statistics.mean(ship.talents.level(a) for a in ship.agents), "liens_max": max(ship.talents.learnt.values(), default=0.0),
    }
    # Dead end: nobody can go out for most of the last hour, or no food left anywhere for a starving crew.
    result["impasse_pct"] = 100.0 * (result["sans_equipage_fin_pct"] > 60 or (samples[-1]["days"] <= 0 and ship.zone_food() < 4)
                                     or samples[-1]["crew"] < 2)
    for name, outcome, _makeshift in ship.campaign.ended if ship.campaign else ():
        ship.stats["%s:%s" % ("perdue" if outcome == "LOST" else "reparee", name)] += 1
    return profile, result, {k: v for k, v in ship.stats.items() if ":" in k or k.startswith("event_")}


def sample(ship):
    crew = [a for a in ship.agents.values() if a.in_crew]
    for i in ship.incidents:
        ship.stats["actif:" + i.tag.split(".")[1]] += 1 / 300
    return {"free": sum(a.status == "Mission" or ship.can_go(a) for a in crew), "crew": len(crew),
            "days": ship.food() / max(1, len(crew)), "stress": statistics.mean(a.stress for a in crew) if crew else 1.0,
            "danger": statistics.mean(ship.danger(z) for z in ship.d.zones), "incidents": len(ship.incidents)}


# What a healthy game looks like. (metric, profiles, lowest, highest)
PLAYING = ("gestionnaire", "equilibre", "explorateur", "prudent")
EVERYBODY_ACTIVE = PLAYING + ("temeraire", "debutant")
TARGETS = [
    ("impasse_pct", PLAYING, 0, 5), ("impasse_pct", ("temeraire", "debutant"), 0, 35),
    ("calme_pct", EVERYBODY_ACTIVE, 0, 15), ("incidents_hasard", PLAYING + ("temeraire",), 10, 50),
    ("incidents_hasard", ("debutant",), 5, 50),   # chance stays away from whoever already has two missions or six problems going
    ("incidents_actifs_moy", PLAYING, 1, 6), ("hasard_bloque", PLAYING, 0, 20),
    ("jours_vivres_fin", PLAYING, 1, 12), ("faim_jours", PLAYING, 0, 2),
    ("equipage_fin", PLAYING, 3, 6), ("perdus", PLAYING, 0.3, 4), ("reussite_pct", ("gestionnaire", "equilibre", "prudent"), 45, 80), ("reussite_pct", ("explorateur",), 33, 80),
    ("engloutis_fin", PLAYING, 0, 4), ("nids_fin", PLAYING, 1, 12),
    # Repair missions, relay, weapons.
    ("rep_perdues_pct", ("gestionnaire", "equilibre", "explorateur"), 0, 20), ("rep_perdues_pct", ("prudent",), 0, 35),
    ("rep_perdues_pct", ("temeraire", "debutant"), 0, 50), ("problemes_max_min", PLAYING, 8, 20),
    ("releves", PLAYING, 0.2, 3), ("armes_trouvees", PLAYING, 2, 10), ("balles", PLAYING, 10, 120),
    ("combats_mains_nues_pct", PLAYING, 0, 30),
    # Who goes must matter (9 to 10 points without talents), and a bad day must not cripple everybody.
    ("ecart_choix_pts", PLAYING, 11, 20), ("blessures", PLAYING, 3, 14), ("niveau_equipage", PLAYING, 2, 4.5),
    ("joueur_a_terre", ("equilibre", "explorateur"), 0.3, 5), ("affame_min", PLAYING, 0, 15),
]


def run(ini=None, hours=5.0, seeds=40, profiles=None, without=None):
    names = [p.name for p in PROFILES]
    chosen = [names.index(p) for p in profiles] if profiles else range(len(names))
    jobs = [(p, s, hours) for p in chosen for s in range(seeds)]
    table, details = {}, {}
    with Pool(initializer=_init, initargs=(ini, without)) as pool:
        for profile, result, detail in pool.imap_unordered(play, jobs, chunksize=4):
            for key, value in result.items():
                table.setdefault(names[profile], {}).setdefault(key, []).append(value)
            for key, value in detail.items():
                bucket = details.setdefault(names[profile], {})
                bucket[key] = bucket.get(key, 0) + value / seeds
    means = {p: {k: statistics.mean(v) for k, v in rows.items()} for p, rows in table.items()}
    return {p: means[p] for p in names if p in means}, details


def missed_targets(means):
    missed = []
    for metric, profiles, low, high in TARGETS:
        for p in profiles:
            if p in means and not low <= means[p][metric] <= high:
                missed.append("%s / %s = %.1f (attendu %g à %g)" % (p, metric, means[p][metric], low, high))
    return missed


def trace(ini, profile, seed, hours):
    _init(ini)
    ship = Ship(_data, next(p for p in PROFILES if p.name == profile), seed)
    while ship.elapsed < hours * 3600:
        ship.step()
    for when, kind, text in ship.log:
        print("%5.1f min  %-16s %s" % (when / 60, kind, text))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--ini")
    parser.add_argument("--hours", type=float, default=5.0)
    parser.add_argument("--seeds", type=int, default=40)
    parser.add_argument("--profile", action="append")
    parser.add_argument("--details", action="store_true", help="incidents and mission events by kind")
    parser.add_argument("--json", help="write the averages here")
    parser.add_argument("--trace", type=int, metavar="SEED")
    parser.add_argument("--without", choices=sorted(SYSTEMS))
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    if args.trace is not None:
        trace(args.ini, (args.profile or ["equilibre"])[0], args.trace, args.hours)
        return 0
    means, details = run(args.ini, args.hours, args.seeds, args.profile, args.without)
    width = max(len(k) for k in next(iter(means.values())))
    print("%-*s" % (width, "moyenne par partie") + "".join("%14s" % p for p in means))
    for key in next(iter(means.values())):
        print("%-*s" % (width, key) + "".join("%14.1f" % m[key] for m in means.values()))
    if args.details:
        for p, rows in details.items():
            print("\n%s : %s" % (p, ", ".join("%s %.1f" % kv for kv in sorted(rows.items(), key=lambda kv: -kv[1]))))
    if args.json:
        with open(args.json, "w", encoding="utf-8") as out:
            json.dump(means, out, indent=1, ensure_ascii=False)
    missed = missed_targets(means)
    print("\nObjectifs manqués : %d" % len(missed))
    for line in missed:
        print("  - " + line)
    return 1 if args.check and missed else 0


if __name__ == "__main__":
    sys.exit(main())
