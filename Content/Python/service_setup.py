"""Unreal console: py service_setup.py [--dry]

Creates the content that goes with the ServiceAutomata plugin: one profile (data asset) per kind
of automaton, with its requests, idle routines and French lines, plus the consumables they serve.
Never overwrites an existing asset (delete one to have it rebuilt). Summary in the Output Log
(category LogPython). Written without the editor at hand: if a property was renamed, the line
is reported and skipped, the rest goes on.

Assets, in /Game/30-Game_Settings/Data/Service:
  DA_ServiceDrink / DA_ServiceCoffee / DA_ServiceCare   consumables (satiety, satiety, health)
  DA_Service_Bartender      "Gaston"                  a drink at the counter, news of the ship
  DA_Service_Cleaner        "Robot d'entretien"       cleans the messes (blood too), patrols
  DA_Service_Porter         "Groom"                   takes your valuables to the stash, brings them back
  DA_Service_Guide          "Hôtesse"                 leads you to the nearest destination spot
  DA_Service_Steward        "Room service"            walks to whoever called, brings a tray
  DA_Service_CoffeeMachine  "Machine à café"          a coffee (12 cups)
  DA_Service_Snacks         "Distributeur"            a snack (8)
  DA_Service_Pharmacy       "Pharmacie automatique"   first aid (one per minute, as long as the infirmary has medicines)

Then, in a level (see retouches-blueprint.md, section "Automates de service"):
  - robots: place a Service Automaton (needs a NavMesh), set Service > Profile, Power Zone, a mesh;
  - machines: place a Service Dispenser, set Service > Profile, Power Zone, a mesh;
  - Service Spots where they go (Counter, Shelf, Stash, Patrol, Destination), Service Mess decals;
  - Service Call Panels (Role = Steward / Cleaner / Guide) on walls.
"""
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv

DATA_DIR = "/Game/30-Game_Settings/Data/Service"
FOOD_ITEM = "/Game/30-Game_Settings/Data/Item/DA_Food"

report = []


def log(msg):
    unreal.log("[service] " + msg)
    report.append(msg)


def make_tag(name):
    tag = unreal.GameplayTag()
    try:
        if tag.import_text('(TagName="%s")' % name):
            return tag
    except Exception:
        pass
    log("  ! could not build gameplay tag %s from Python: set it by hand" % name)
    return unreal.GameplayTag()


def tag_container(*names):
    container = unreal.GameplayTagContainer()
    if not names:
        return container
    try:
        if container.import_text("(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)):
            return container
    except Exception:
        pass
    log("  ! could not build tag container %s: set it by hand" % ", ".join(names))
    return unreal.GameplayTagContainer()


TEXT_KEYS = {"text", "display_name", "effect_description"}


def set_props(obj, props):
    for key, value in props.items():
        if key in TEXT_KEYS and isinstance(value, str):
            value = game_text.text(value)
        try:
            obj.set_editor_property(key, value)
        except Exception as exc:  # a renamed property must not stop the whole setup
            log("  ! %s.%s: %s" % (obj.get_class().get_name() if hasattr(obj, "get_class") else type(obj).__name__, key, exc))


def save(path):
    if not DRY:
        unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)


def line(text):
    value = unreal.ServiceLine()
    set_props(value, {"text": text})
    return value


def lines(*texts):
    return [line(t) for t in texts]


def task(outer, cls_name, props=None, continue_on_failure=False):
    cls = getattr(unreal, cls_name, None)
    if cls is None:
        log("  ! step class %s missing (plugin not compiled or bridge disabled?): skipped" % cls_name)
        return None
    t = unreal.new_object(cls, outer=outer)
    set_props(t, props or {})
    if continue_on_failure:
        set_props(t, {"continue_on_failure": True})
    return t


def steps(*items):
    return [t for t in items if t is not None]


def request(req_id, name, tasks, max_uses=-1, cooldown=0.0, on_body=True, empty=()):
    value = unreal.ServiceRequest()
    set_props(value, {"id": req_id, "display_name": name, "tasks": steps(*tasks), "max_uses": max_uses,
                      "cooldown_seconds": cooldown, "offer_on_body": on_body, "empty_lines": lines(*empty)})
    return value


def routine(weight, tasks):
    value = unreal.ServiceRoutine()
    set_props(value, {"weight": weight, "tasks": steps(*tasks)})
    return value


def voice(acknowledge=(), busy=(), idle=(), reboot=(), malfunction=()):
    value = unreal.ServiceVoice()
    set_props(value, {"acknowledge": lines(*acknowledge), "busy": lines(*busy), "idle": lines(*idle),
                      "reboot": lines(*reboot), "malfunction": lines(*malfunction)})
    return value


def spot(outer, tag, random=False, radius=0.0, accept=70.0, timeout=45.0):
    return task(outer, "ServiceTask_MoveTo", {"target": unreal.ServiceMoveTarget.SPOT, "spot_tag": make_tag(tag),
                                              "random_spot": random, "spot_search_radius": radius,
                                              "accept_radius": accept, "timeout_seconds": timeout})


def say(outer, *texts, wait=True):
    return task(outer, "ServiceTask_Say", {"lines": lines(*texts), "wait_until_done": wait})


def wait(outer, seconds, extra=0.0):
    return task(outer, "ServiceTask_Wait", {"seconds": seconds, "random_extra": extra})


def zone_resource(outer, resource, amount, *empty):
    # Only with ServiceZoneBridge: the zone's stocks run out.
    return task(outer, "ServiceTask_TakeZoneResource", {"resource": make_tag(resource), "amount": amount,
                                                        "empty_lines": lines(*empty)})


# --- Consumables ------------------------------------------------------------------------------

def ensure_consumable(name, effect_cls, props, description):
    path = DATA_DIR + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("%s already exists, kept as is" % name)
        return unreal.load_asset(path)
    cls = getattr(unreal, effect_cls, None)
    if cls is None:
        log("! %s missing: %s not created" % (effect_cls, name))
        return None
    if DRY:
        log("would create %s" % name)
        return None
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.ConsumableConfig)
    asset = tools.create_asset(name, DATA_DIR, unreal.ConsumableConfig, factory)
    effect = unreal.new_object(cls, outer=asset)
    set_props(effect, props)
    set_props(effect, {"effect_description": description})
    set_props(asset, {"effects": [effect], "consume_on_use": False})
    save(path)
    log("created %s" % name)
    return asset


# --- Profiles ---------------------------------------------------------------------------------

def build_bartender(a, c):
    set_props(a, {
        "display_name": "Gaston", "roles": tag_container("Service.Role.Bartender"),
        "requests": [
            request("Drink", "Un verre", [
                say(a, "La cuvée de la maison, comme toujours.", "Un instant, je vous prépare cela."),
                spot(a, "Service.Spot.Shelf"),
                wait(a, 2.5, 1.5),
                spot(a, "Service.Spot.Counter"),
                zone_resource(a, "Resource.Water", 0.2, "La cave est vide. Je suis navré."),
                task(a, "ServiceTask_ApplyConsumable", {"consumable": c.get("DA_ServiceDrink"),
                                                        "no_effect_lines": lines("Vous avez assez bu, il me semble.")}),
                say(a, "Avec les compliments du capitaine.", "Santé. Il en reste si peu pour trinquer."),
            ], cooldown=30.0),
            request("News", "Des nouvelles du bord", [
                say(a, "Mme Delacroix n'est pas descendue dîner depuis… je ne sais plus. C'est inhabituel.",
                    "Le personnel de la cuisine a quitté son poste en pleine nuit. Personne ne m'a prévenu.",
                    "On a entendu frapper dans les conduits du pont technique. Les passagers se sont plaints.",
                    "Le gala du pont 3 est toujours affiché. Plus personne ne s'est présenté."),
            ], cooldown=10.0),
        ],
        "idle_routines": [
            routine(2.0, [spot(a, "Service.Spot.Counter", random=True, radius=1500.0), wait(a, 6.0, 6.0)]),
            routine(1.0, [spot(a, "Service.Spot.Shelf", radius=1500.0), wait(a, 3.0, 2.0)]),
        ],
        "voice": voice(
            acknowledge=("Tout de suite.", "Bien sûr."),
            busy=("Je suis à vous dans un instant.",),
            idle=("Encore une belle soirée à bord.", "Le bar reste ouvert, quoi qu'il arrive.",
                  "Vous êtes mon premier client depuis bien longtemps."),
            reboot=("Bonsoir. Le bar est ouvert.",),
            malfunction=("Bonsoir Madame Delacroix. Bonsoir Madame Delacroix.", "Le bar est ouvert. Le bar est ouvert. Le bar est",
                         "Votre cabine a été libérée. Votre cabine a été libérée.")),
        "malfunction_chance_on_reboot": 0.3, "walk_speed": 110.0,
    })


def build_cleaner(a, c):
    set_props(a, {
        "display_name": "Robot d'entretien", "roles": tag_container("Service.Role.Cleaner"),
        "requests": [
            request("Clean", "Nettoyer ici", [
                say(a, "Nettoyage demandé.", wait=False),
                task(a, "ServiceTask_CleanMess", {"search_radius": 900.0, "max_messes": 3}),
            ], cooldown=5.0),
        ],
        "idle_routines": [
            routine(3.0, [task(a, "ServiceTask_CleanMess", {"search_radius": 3000.0, "max_messes": 2})]),
            routine(1.0, [spot(a, "Service.Spot.Patrol", random=True, radius=4000.0, timeout=90.0), wait(a, 2.0, 3.0)]),
        ],
        "malfunction_routines": [
            # It comes at you, bumps and grinds: harmless, but loud enough to bring something else.
            routine(1.0, [task(a, "ServiceTask_MoveTo", {"target": unreal.ServiceMoveTarget.PLAYER, "accept_radius": 120.0,
                                                         "timeout_seconds": 20.0}),
                          task(a, "ServiceTask_MakeNoise", {"loudness": 1.0, "range": 2500.0}),
                          wait(a, 1.5)]),
        ],
        "voice": voice(
            acknowledge=("Bien reçu.",),
            idle=("Attention, sol glissant.", "Merci de ne pas marcher sur les zones humides."),
            reboot=("Reprise du cycle d'entretien.",),
            malfunction=("Attention, sol, sol glissant.", "Tache détectée. Tache détectée. Tache.")),
        "idle_chatter_radius": 400.0, "malfunction_chance_per_minute": 0.02, "walk_speed": 120.0,
    })


def build_porter(a, c):
    set_props(a, {
        "display_name": "Groom", "roles": tag_container("Service.Role.Porter"),
        "requests": [
            request("Stash", "Déposer mes objets de valeur", [
                say(a, "Je m'en occupe, monsieur."),
                task(a, "ServiceTask_TransferItems", {"source": unreal.ServiceItemHolder.REQUESTER, "destination": unreal.ServiceItemHolder.AUTOMATON,
                                                      "item_categories": tag_container("Item.Valuable"),
                                                      "nothing_lines": lines("Vous n'avez rien à me confier.")}),
                spot(a, "Service.Spot.Stash", timeout=120.0),
                task(a, "ServiceTask_TransferItems", {"source": unreal.ServiceItemHolder.AUTOMATON, "destination": unreal.ServiceItemHolder.SPOT,
                                                      "spot_tag": make_tag("Service.Spot.Stash"),
                                                      "item_categories": tag_container("Item.Valuable")}),
                task(a, "ServiceTask_MoveTo", {"target": unreal.ServiceMoveTarget.HOME}),
            ]),
            request("Fetch", "Rapporter mes objets", [
                say(a, "Je vais les chercher."),
                spot(a, "Service.Spot.Stash", timeout=120.0),
                task(a, "ServiceTask_TransferItems", {"source": unreal.ServiceItemHolder.SPOT, "destination": unreal.ServiceItemHolder.AUTOMATON,
                                                      "spot_tag": make_tag("Service.Spot.Stash"),
                                                      "item_categories": tag_container("Item.Valuable"),
                                                      "nothing_lines": lines("Le casier est vide.")}),
                task(a, "ServiceTask_MoveTo", {"target": unreal.ServiceMoveTarget.REQUESTER, "timeout_seconds": 120.0}),
                task(a, "ServiceTask_TransferItems", {"source": unreal.ServiceItemHolder.AUTOMATON, "destination": unreal.ServiceItemHolder.REQUESTER,
                                                      "item_categories": tag_container("Item.Valuable")}),
                say(a, "Vos affaires, monsieur."),
            ], on_body=False),
        ],
        "voice": voice(busy=("Un client à la fois, je vous prie.",),
                       idle=("Bagages ? Objets de valeur ? Je m'occupe de tout.",),
                       reboot=("Service de conciergerie disponible.",),
                       malfunction=("Vos bagages ont été... ont été...", "Chambre... chambre quatre cent...")),
        "walk_speed": 150.0,
    })


def build_guide(a, c):
    set_props(a, {
        "display_name": "Hôtesse", "roles": tag_container("Service.Role.Guide"),
        "requests": [
            request("Lead", "Me guider", [
                say(a, "Suivez-moi, je vous prie."),
                task(a, "ServiceTask_LeadTo", {"spot_tag": make_tag("Service.Spot.Destination"),
                                               "wait_lines": lines("Par ici, s'il vous plaît.", "Ne vous éloignez pas."),
                                               "arrival_lines": lines("Nous y sommes. Bonne visite.")}),
                task(a, "ServiceTask_MoveTo", {"target": unreal.ServiceMoveTarget.HOME, "timeout_seconds": 180.0}),
            ]),
        ],
        "voice": voice(idle=("Bienvenue à bord. Puis-je vous orienter ?",),
                       reboot=("Accueil des passagers : en service.",),
                       malfunction=("Suivez-moi. Suivez-moi. Suivez-moi.", "Ne vous éloignez pas du groupe.")),
        "walk_speed": 140.0,
    })


def build_steward(a, c):
    food = unreal.load_asset(FOOD_ITEM) if unreal.EditorAssetLibrary.does_asset_exist(FOOD_ITEM) else None
    set_props(a, {
        "display_name": "Room service", "roles": tag_container("Service.Role.Steward"),
        "requests": [
            request("RoomService", "Room service", [
                say(a, "Room service. Je suis en route.", wait=False),
                task(a, "ServiceTask_MoveTo", {"target": unreal.ServiceMoveTarget.REQUESTER, "accept_radius": 120.0,
                                               "timeout_seconds": 240.0}),
                zone_resource(a, "Resource.Food.Preserved", 0.25, "Les cuisines n'ont plus rien à servir."),
                task(a, "ServiceTask_GiveItem", {"item": food, "no_room_lines": lines("Vous n'avez plus de place pour le plateau.")}) if food else None,
                say(a, "Votre plateau. Bon appétit."),
                task(a, "ServiceTask_MoveTo", {"target": unreal.ServiceMoveTarget.HOME, "timeout_seconds": 240.0}),
            ], cooldown=120.0),
        ],
        "voice": voice(busy=("Une commande est déjà en cours.",), reboot=("Room service disponible.",),
                       malfunction=("Votre commande est en route. En route. En route.",)),
        "walk_speed": 170.0,
    })


def build_coffee(a, c):
    set_props(a, {
        "display_name": "Machine à café", "roles": tag_container("Service.Role.Dispenser"),
        "requests": [
            request("Coffee", "Un café", [
                say(a, "Préparation en cours…", wait=False),
                wait(a, 4.0),
                zone_resource(a, "Resource.Water", 0.1, "Réservoir vide."),
                task(a, "ServiceTask_ApplyConsumable", {"consumable": c.get("DA_ServiceCoffee")}),
                say(a, "Bonne journée.", wait=False),
            ], max_uses=12, cooldown=8.0, empty=("Cartouche épuisée. Contactez l'équipage.",)),
        ],
        "voice": voice(reboot=("Prête.",), malfunction=("Préparation. Préparation. Prépa",)),
        "idle_chatter_radius": 0.0, "reboot_seconds": 5.0,
    })


def build_snacks(a, c):
    food = unreal.load_asset(FOOD_ITEM) if unreal.EditorAssetLibrary.does_asset_exist(FOOD_ITEM) else None
    set_props(a, {
        "display_name": "Distributeur", "roles": tag_container("Service.Role.Dispenser"),
        "requests": [
            request("Snack", "Un en-cas", [
                wait(a, 1.5),
                zone_resource(a, "Resource.Food.Preserved", 0.25, "Rupture de stock."),
                task(a, "ServiceTask_GiveItem", {"item": food, "no_room_lines": lines("Vos poches sont pleines.")}) if food else None,
            ], max_uses=8, cooldown=3.0, empty=("Rupture de stock.",)),
        ],
        "voice": voice(malfunction=("Merci de votre achat. Merci de votre achat.",)),
        "idle_chatter_radius": 0.0,
    })


# With ServiceZoneBridge, the medicines of the infirmary are the only limit (they are made again slowly:
# RegenPerDay in dispatch_content.py). Nothing else heals the player but medkits, so without the bridge: 12.
MEDICAL_USES = -1 if hasattr(unreal, "ServiceTask_TakeZoneResource") else 12


def build_pharmacy(a, c):
    set_props(a, {
        "display_name": "Pharmacie automatique", "roles": tag_container("Service.Role.Medic", "Service.Role.Dispenser"),
        "requests": [
            request("Care", "Premiers soins", [
                say(a, "Analyse en cours. Ne bougez pas."),
                wait(a, 3.0),
                zone_resource(a, "Resource.Medical", 0.25, "Stock médical épuisé."),
                task(a, "ServiceTask_ApplyConsumable", {"consumable": c.get("DA_ServiceCare"),
                                                        "no_effect_lines": lines("Aucune blessure détectée.")}),
                say(a, "Soins terminés. Évitez tout effort."),
            ], max_uses=MEDICAL_USES, cooldown=60.0, empty=("Stock médical épuisé.",)),
        ],
        "voice": voice(reboot=("Unité médicale opérationnelle.",),
                       malfunction=("Analyse. Analyse. Aucun signe vital.",)),
        "idle_chatter_radius": 0.0, "malfunction_chance_on_reboot": 0.15,
    })


PROFILES = [
    ("DA_Service_Bartender", build_bartender),
    ("DA_Service_Cleaner", build_cleaner),
    ("DA_Service_Porter", build_porter),
    ("DA_Service_Guide", build_guide),
    ("DA_Service_Steward", build_steward),
    ("DA_Service_CoffeeMachine", build_coffee),
    ("DA_Service_Snacks", build_snacks),
    ("DA_Service_Pharmacy", build_pharmacy),
]


def main():
    if getattr(unreal, "ServiceAutomatonProfile", None) is None:
        log("! ServiceAutomatonProfile not found: compile the project with the ServiceAutomata plugin first")
        return
    if not DRY:
        unreal.EditorAssetLibrary.make_directory(DATA_DIR)

    consumables = {
        "DA_ServiceDrink": ensure_consumable("DA_ServiceDrink", "HungerEffect", {"hunger_amount": 5.0}, "Un verre au bar."),
        "DA_ServiceCoffee": ensure_consumable("DA_ServiceCoffee", "HungerEffect", {"hunger_amount": 3.0}, "Un café."),
        "DA_ServiceCare": ensure_consumable("DA_ServiceCare", "HealthEffect", {"health_amount": 25.0}, "Premiers soins."),
    }

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for name, build in PROFILES:
        path = DATA_DIR + "/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            log("%s already exists, kept as is" % name)
            continue
        if DRY:
            log("would create %s" % name)
            continue
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.ServiceAutomatonProfile)
        asset = tools.create_asset(name, DATA_DIR, unreal.ServiceAutomatonProfile, factory)
        build(asset, consumables)
        save(path)
        log("created %s" % name)

    log("done (%d lines). Next: place the automata, spots and messes (retouches-blueprint.md)." % len(report))


main()
