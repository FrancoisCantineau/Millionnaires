"""What the level needs, step by step (same numbers as Docs/MiseEnPlace/README.md).

A rule reads the level and calls one of:
  book.lacks(what, gesture)          the step cannot work without it
  book.wrong(actor, what, gesture)   placed, but badly set
  book.advice(what, gesture, actor)  works without, less well
  book.absent(what, gesture)         optional and not placed
  book.ok(what)
Texts are in French: they are shown to whoever builds the level. Nothing here changes the level,
except stay_loaded(), called by check_level.py --fix-streaming.
"""
import unreal

from ship_story import table as story_table, terminals as story_terminals

from .level import asset_name, blueprint_components, has_mesh, prop, tables, tag, tags, text, under

PLAYER_BP = "/Game/20-Blueprints/Player/BP_MillionnairePlayerBase"
DATA = "/Game/30-Game_Settings/Data"
CONTROL_AREA = "Area.ControlRoom"
CONTROL_ZONE = "Zone.Command.ControlRoom"
RELAY = "Objective.SubstationB.Relay"
SUBSTATION = "Zone.Technical.Substation"
FARM = "Zone.Food.Hydroponics"
FARM_BEDS = 6               # Farms > Beds, Project Settings > Hydroponics
MEDBAY = "Zone.Medbay"      # its medicines are those of Zone.Medbay.Pharmacy, a child zone

# Searched for all over the level by the game: must stay loaded, however far the player is.
ALWAYS_LOADED = ["RepairPoint", "MissionAreaVolume", "ZoneVolume", "RecoveryPoint", "CrewRelayStart", "PlayerStart", "CreatureNestSite",
                 "SabotageSite", "CrewRescueDirector", "IntercomStation", "PlanetWeatherRig"]

PLAYER_COMPONENTS = [
    ("InteractionComponent", "apply_retouches"), ("FlashlightEquipmentComponent", "apply_retouches"), ("HungerComponent", "apply_retouches"),
    ("SpeedProfileComponent", "apply_retouches"), ("UpgradeReceiverComponent", "apply_retouches"),
    ("OnboardingPlayerComponent", "apply_retouches"), ("NoiseEmitterComponent", "creature_setup"),
    ("WeaponsManagerComponent", "weapons_content"), ("WeaponSaveComponent", "weapons_content"),
    ("GrowthTorchComponent", "organic_growth_setup"), ("TraversalMovesComponent", "traversal_moves_setup"),
    ("DeathHandlerComponent", "player_recovery_setup"), ("RecoveryComponent", "player_recovery_setup"),
    ("BodyCarrierComponent", "player_recovery_setup"), ("RemoteOperatorComponent", "remote_operation_setup"),
    ("ZeroGravityMovementComponent", "zero_gravity_setup"),
]
ASSETS = [
    (DATA + "/Terminals/DA_Terminal_ControlRoom", "missions_content"), (DATA + "/Missions/DA_Mission_SubstationB", "missions_content"),
    (DATA + "/Campaigns/DA_Campaign_Main", "campaign_content"), (DATA + "/Incidents/DA_Incident_PowerFailure", "incidents_content"),
    (DATA + "/Onboarding/DA_Scenario_PremierQuart", "onboarding_setup"),
    ("/Game/20-Blueprints/Terminals/BP_Terminal", "terminals_content"),
]


def rerun(scripts):
    return "Dans la console : py setup_game.py --only %s" % " ".join(sorted(set(scripts)))


def name_of(actor):
    return str(actor.get_actor_label())


def zone_field(book, actor, obj, field="zone", where="Zone", example="Zone.Quarter.Deck1"):
    """True when a zone tag is set, else reports it."""
    if tag(obj, field):
        return True
    book.wrong(actor, "%s est vide" % where, "Détails > %s : choisir la zone de la pièce (ex. %s)" % (where, example))
    return False


# ---- 1. The loop ------------------------------------------------------------------------------------

def content(level, book):
    missing = [(path, script) for path, script in ASSETS if not unreal.EditorAssetLibrary.does_asset_exist(path)]
    if missing:
        book.lacks("Contenu pas encore créé : %s" % ", ".join(p.rsplit("/", 1)[1] for p, _ in missing), rerun(s for _, s in missing))
    else:
        book.ok("Contenu créé")
    parts = blueprint_components(PLAYER_BP)
    if parts is None:
        book.advice("Impossible de lire BP_MillionnairePlayerBase", "L'ouvrir et vérifier ses composants (Docs/MiseEnPlace, étape 1)")
        return
    lost = []
    for cls_name, script in PLAYER_COMPONENTS:
        cls = level.cls(cls_name)
        if cls and not any(isinstance(p, cls) for p in parts):
            lost.append((cls_name, script))
    if lost:
        book.lacks("Le joueur n'a pas : %s" % ", ".join(n.replace("Component", "") for n, _ in lost), rerun(s for _, s in lost))
    else:
        book.ok("Composants du joueur")


def game_mode(level, book):
    settings = level.world.get_world_settings() if level.world else None
    if settings and not prop(settings, "default_game_mode"):
        book.lacks("Le niveau n'a pas de Game Mode : le jeu lancerait celui des essais",
                   "World Settings > GameMode Override : BP_MillionaireGM")
    else:
        book.ok("Game Mode du niveau")


def control_room(level, book):
    volumes = level.find("MissionAreaVolume")
    rooms = [v for v in volumes if tag(v, "area_tag") == CONTROL_AREA]
    for volume in volumes:
        if not tag(volume, "area_tag"):
            book.wrong(volume, "Area Tag est vide", "Détails > Mission > Area Tag : %s pour la salle de commandes" % CONTROL_AREA)
    if not rooms:
        book.lacks("Pas de zone de départ et de retour",
                   "Place Actors > Mission Area Volume, agrandir sa boîte à toute la salle de commandes, Area Tag = %s" % CONTROL_AREA)
        return
    book.ok("Zone de la salle de commandes")
    starts = level.find("PlayerStart")
    if not starts:
        book.lacks("Pas de Player Start", "En poser un dans la salle de commandes")
    elif any(level.inside(r, s) is None for r in rooms for s in starts):
        book.advice("Impossible de dire si le Player Start est dans la salle de commandes", "Le vérifier à l'œil", starts[0])
    elif not any(level.inside(r, s) for r in rooms for s in starts):
        book.wrong(starts[0], "Le joueur n'apparaît pas dans la salle de commandes",
                   "Déplacer le Player Start dans la boîte de %s, ou agrandir la boîte (sans cela la mission part comme si le joueur était déjà sorti)"
                   % name_of(rooms[0]))
    else:
        book.ok("Player Start dans la salle de commandes")
    if len(starts) > 1:
        book.advice("%d Player Start : le jeu en prend un au hasard" % len(starts), "N'en garder qu'un", starts[0])


def dashboard(level, book):
    boards = [t for t in level.find("TerminalActor") if asset_name(prop(t, "definition")) == "DA_Terminal_ControlRoom"]
    if not boards:
        book.lacks("Pas de tableau de bord",
                   "Glisser BP_Terminal dans la salle de commandes, Definition = DA_Terminal_ControlRoom, Terminal Id = ControlRoom, Needs Power décoché")
        return
    for board in boards:
        good = True
        if text(prop(board, "terminal_id")) != "ControlRoom":
            good = book.wrong(board, "Terminal Id n'est pas ControlRoom", "Détails > Terminal Id : ControlRoom")
        if prop(board, "needs_power"):
            good = book.wrong(board, "Il s'éteint pendant une coupure", "Décocher Needs Power")
        if not has_mesh(prop(board, "body")):
            good = book.wrong(board, "Pas de mesh : le terminal est invisible",
                              "Composant Body : choisir un mesh, puis placer ScreenWidget sur l'écran et CameraViewPoint en face")
        rooms = [v for v in level.find("MissionAreaVolume") if tag(v, "area_tag") == CONTROL_AREA]
        if rooms and all(level.inside(r, board) is False for r in rooms):
            good = book.wrong(board, "Il est hors de la zone de la salle de commandes", "Le déplacer, ou agrandir le Mission Area Volume")
        if good is not False:
            book.ok("Tableau de bord")


def substation(level, book):
    points = [(a, c) for a, c in level.carriers("RepairPointComponent") if tag(c, "repair_tag") == RELAY]
    if not points:
        book.lacks("Pas de relais à réparer (sous-station B)",
                   "Poser un Repair Point loin de la salle de commandes. Composant Repair : Repair Tag = %s, Problem Tag = Incident.Power, Zone = %s. "
                   "Ajouter un composant Mission Objective, Objective Tag = %s" % (RELAY, SUBSTATION, RELAY))
        return
    actor, point = points[0]
    good = True
    if tag(point, "problem_tag") != "Incident.Power":
        good = book.wrong(actor, "Problem Tag n'est pas Incident.Power : la panne ne le casse pas", "Composant Repair > Problem Tag : Incident.Power")
    if tag(point, "zone") != SUBSTATION:
        good = book.wrong(actor, "Zone n'est pas %s" % SUBSTATION, "Composant Repair > Zone : %s" % SUBSTATION)
    if good is not False:
        book.ok("Relais de la sous-station B")

    for panel in level.find("ShipPowerPanel"):
        zones = tags(panel, "zones")
        if any(under(SUBSTATION, z) for z in zones):
            book.wrong(panel, "Ce panneau rallume la sous-station en une seconde : il court-circuite la mission",
                       "Retirer %s de Zones (garder les autres zones)" % ", ".join(z for z in zones if under(SUBSTATION, z)))
    lamps = [l for cls in ("ShipPointLamp", "ShipSpotLamp") for l in level.find(cls)]
    if not any(under(tag(l, "zone_type"), SUBSTATION) for l in lamps):
        book.advice("Aucune lampe n'a la zone %s : la panne ne se verra pas" % SUBSTATION,
                    "Sélectionner les lampes de la pièce du relais, Zone Type = %s" % SUBSTATION, actor)


def repair_points(level, book):
    """True for every repair point, whatever its mission."""
    seen = {}
    for actor, point in level.carriers("RepairPointComponent"):
        name = tag(point, "repair_tag")
        if not name:
            book.wrong(actor, "Repair Tag est vide", "Composant Repair > Repair Tag : celui de la mission (tableau de l'étape 4 du guide)")
            continue
        if name in seen:
            book.wrong(actor, "Même Repair Tag que %s (%s)" % (seen[name], name), "Chaque point de réparation a le sien")
        seen[name] = name_of(actor)
        if not has_mesh(prop(actor, "mesh")) and not actor.get_components_by_class(unreal.StaticMeshComponent)[1:]:
            book.advice("%s n'a pas de mesh : le joueur ne voit rien à réparer" % name_of(actor), "Composant Mesh : choisir une armoire, une vanne...", actor)
        if not name.startswith("Objective."):
            continue
        objectives = [tag(c, "objective_tag") for c in actor.get_components_by_class(level.cls("MissionObjectiveComponent"))]
        if name not in objectives:
            if objectives:
                book.wrong(actor, "Objective Tag (%s) différent de Repair Tag (%s)" % (objectives[0] or "vide", name),
                           "Composant Mission Objective > Objective Tag : %s" % name)
            else:
                book.wrong(actor, "Pas de composant Mission Objective : la mission n'arrivera jamais",
                           "Add > Mission Objective, Objective Tag = %s" % name)


# ---- 2. Death and relay -------------------------------------------------------------------------------

def death(level, book):
    beds = level.find("RecoveryPoint")
    if not beds:
        book.absent("Lits d'infirmerie", "Poser un Recovery Point par lit. Sans lui, le joueur se réveille au Player Start et un corps ramené ne sert à rien")
    elif not any(prop(b, "enabled") and prop(b, "accepts_bodies") for b in beds):
        book.wrong(beds[0], "Aucun lit n'accepte les corps", "Cocher Enabled et Accepts Bodies sur au moins un")
    else:
        book.ok("Lits d'infirmerie : %d" % len(beds))
    if level.find("CrewRelayStart"):
        book.ok("Arrivée de la relève")
    else:
        book.absent("Arrivée de la relève", "Poser un Crew Relay Start à la porte de la salle de commandes, flèche vers l'intérieur. Sans lui : le Player Start")


# ---- 3. Zones -------------------------------------------------------------------------------------------

def zones(level, book):
    volumes = level.find("ZoneVolume")
    covered = set()
    for volume in volumes:
        if zone_field(book, volume, volume, "zone_tag", "Zone Tag"):
            covered.add(tag(volume, "zone_tag"))
    wanted = {CONTROL_ZONE: "salle de commandes", SUBSTATION: "sous-station B"}
    for actor, point in level.carriers("RepairPointComponent"):
        if tag(point, "zone"):
            wanted.setdefault(tag(point, "zone"), "où se trouve %s" % name_of(actor))
    for zone, why in sorted(wanted.items()):
        if not any(under(c, zone) for c in covered):
            book.absent("Volume de la zone %s (%s)" % (zone, why), "Poser un Zone Volume sur toute la zone, Zone Tag = %s" % zone)
    if covered:
        book.ok("Zones délimitées : %s" % ", ".join(sorted(covered)))


# ---- 4. Missions that follow -------------------------------------------------------------------------------

def campaign(level, book):
    missions, = tables("campaign_content", "MISSIONS")
    placed = {}
    for actor, point in level.carriers("RepairPointComponent"):
        placed.setdefault(tag(point, "repair_tag"), (actor, point))
    for mission in missions:
        if mission["zone"].startswith("Zone.Test"):
            continue
        wanted = [t for step in mission["steps"] for t in step]
        here = [t for t in wanted if t in placed]
        if not here:
            book.absent("%s (%s)" % (mission["title"], mission["zone"]), "%d Repair Point à poser : %s" % (len(wanted), ", ".join(wanted)))
            continue
        if len(here) < len(wanted):
            book.wrong(placed[here[0]][0], "%s : il manque %s, la mission n'arrivera pas" % (mission["title"], ", ".join(t for t in wanted if t not in here)),
                       "Poser un Repair Point (et son Mission Objective) pour chaque tag manquant")
        else:
            book.ok(mission["title"])
        for name in here:
            actor, point = placed[name]
            if tag(point, "problem_tag"):
                book.wrong(actor, "Problem Tag doit être vide ici : la recette décide", "Composant Repair > Problem Tag : Clear")
            if tag(point, "zone") != mission["zone"]:
                book.wrong(actor, "Zone est %s au lieu de %s" % (tag(point, "zone") or "vide", mission["zone"]),
                           "Composant Repair > Zone : %s" % mission["zone"])


# ---- 5. Shortcuts ----------------------------------------------------------------------------------------------

KINDS = {"DOOR": "un Shortcut Door", "DUCT": "un Shortcut Debris", "LADDER": "un Shortcut Ladder", "HATCH": "un Passage Hatch",
         "ELEVATOR": "un Passage Elevator et son Repair Point"}


def shortcuts(level, book):
    table, = tables("shortcuts_content", "SHORTCUTS")
    known = {row[0]: row for row in table}
    placed = set()
    for actor, part in level.carriers("ShortcutComponent"):
        name = tag(part, "shortcut_tag")
        if not name:
            book.wrong(actor, "Shortcut Tag est vide", "Composant Shortcut > Shortcut Tag : voir le tableau de Docs/Raccourcis")
        else:
            placed.add(name)
            if name not in known and not name.startswith("Shortcut.Test"):
                book.advice("%s n'est pas dans la liste des raccourcis : ni carte, ni gain de temps" % name,
                            "Choisir un tag de Docs/Raccourcis, ou l'ajouter dans shortcuts_content.py", actor)
    for passage in level.find("PassageBase"):
        placed.update(t for t in [tag(passage, "link_tag")] if t in known)

    for door in level.find("ShortcutDoor"):
        part = level.component(door, "ShortcutComponent")
        if not has_mesh(prop(door, "leaf")) and not prop(part, "linked_actors"):
            book.wrong(door, "Ni battant, ni porte liée : rien ne bouge à l'ouverture",
                       "Choisir un mesh pour Leaf, ou mettre la porte du vaisseau dans Linked Actors et décocher Use Blocker")
        elif not has_mesh(prop(door, "leaf")) and prop(door, "use_blocker"):
            book.advice("%s pilote une porte existante mais garde son bloqueur" % name_of(door), "Décocher Use Blocker", door)
    for debris in level.find("ShortcutDebris"):
        if not [p for p in prop(debris, "pieces") or [] if p]:
            book.wrong(debris, "Pieces est vide : rien à dégager", "Lister dans Pieces les meshes qui bouchent le passage, dans l'ordre où ils partent")
    for ladder in level.find("ShortcutLadder"):
        if not has_mesh(prop(ladder, "ladder")):
            book.wrong(ladder, "Pas de mesh d'échelle", "Composant Ladder : choisir le mesh, en position relevée")
        if not prop(level.component(ladder, "ShortcutComponent"), "linked_actors"):
            book.advice("%s ne se grimpe pas une fois en bas" % name_of(ladder),
                        "Poser un Traversal Ladder Volume là où elle arrive, et le mettre dans Linked Actors", ladder)
    relays = {tag(c, "repair_tag") for _, c in level.carriers("RepairPointComponent")}
    for lift in level.find("PassageElevator"):
        name = tag(lift, "link_tag")
        if name.startswith("Shortcut.") and name not in relays:
            book.wrong(lift, "Hors service pour toujours : son relais n'est pas posé", "En bas, un Repair Point avec Repair Tag = %s" % name)

    for row in table:
        if row[0] not in placed:
            book.absent("%s (%s)" % (row[2], row[0]), "Poser %s. S'ouvre depuis %s, mène à %s" % (KINDS[row[1]], row[3], row[4]))
        else:
            book.ok(row[2])


# ---- 6. Equipment of the control room --------------------------------------------------------------------------------

def equipment(level, book):
    for cls, what, gesture in [
        ("ShipScreenActor", "Écran de la carte", "Poser BP_ShipScreen au mur de la salle de commandes"),
        ("UpgradeWorkbench", "Établi", "Poser un Upgrade Workbench et lui donner un mesh"),
        ("DispatchArmoryRack", "Râtelier de l'équipage", "Poser un Dispatch Armory Rack : on y confie une arme à l'équipage"),
        ("DispatchSupplyLocker", "Casier de munitions", "Poser un Dispatch Supply Locker, Item = DA_Ammo_Pistol"),
    ]:
        placed = level.find(cls)
        if not level.cls(cls):
            continue
        # Lockers are told apart by what they hold: one of medkits is not the one of ammo.
        if [a for a in placed if cls != "DispatchSupplyLocker" or "Ammo" in asset_name(prop(a, "item"))]:
            book.ok(what)
        else:
            book.absent(what, gesture)
        for actor in placed:
            if cls == "DispatchSupplyLocker" and not prop(actor, "item"):
                book.wrong(actor, "Item est vide", "Item = DA_Ammo_Pistol pour les munitions, DA_Item_Medkit pour les soins")
            if cls != "ShipScreenActor" and not has_mesh(prop(actor, "mesh")):
                book.wrong(actor, "Pas de mesh : invisible", "Composant Mesh : choisir un mesh")

    # Nothing heals by itself in this game: these two are the player's way back (Docs/Equilibrage).
    if level.cls("DispatchSupplyLocker"):
        if any("Medkit" in asset_name(prop(a, "item")) for a in level.find("DispatchSupplyLocker")):
            book.ok("Caisse de soins")
        else:
            book.absent("Caisse de soins", "Poser un second Dispatch Supply Locker, Item = DA_Item_Medkit, Count Per Use = 1")
    if level.cls("ServiceAutomatonComponent"):
        machines = [(a, c) for a, c in level.carriers("ServiceAutomatonComponent") if "Pharmacy" in asset_name(prop(c, "profile"))]
        medbay = [v for v in level.find("ZoneVolume") if under(tag(v, "zone_tag"), MEDBAY)]
        for actor, part in machines:
            # Same order as the game: Power Zone first, else the volume it stands in.
            zone = tag(part, "power_zone")
            if zone and under(zone, MEDBAY) or not zone and any(level.inside(v, actor) is not False for v in medbay):
                book.ok("Pharmacie automatique")
            else:
                book.wrong(actor, "Hors de l'infirmerie : aucun médicament à donner",
                           "La mettre dans un Zone Volume %s, ou Composant Service > Power Zone = %s" % (MEDBAY, MEDBAY))
        if not machines:
            book.absent("Pharmacie automatique", "Poser un Service Dispenser dans le volume de Zone.Medbay, Profile = DA_Service_Pharmacy")

    stations = level.find("IntercomStation")
    if not any(prop(s, "is_console") for s in stations):
        book.absent("Console d'interphone", "Poser un Intercom Station dans la salle de commandes, Is Console coché, avec ses Intercom Button (Docs/Equipage)")
    else:
        book.ok("Console d'interphone")
    for station in stations:
        if not prop(station, "is_console") and not text(prop(station, "station_name")):
            book.wrong(station, "Station Name est vide", "Écrire le lieu en clair, ex. « Chambre froide, pont 2 »")

    anchors = {tag(c, "anchor_tag") for _, c in level.carriers("OnboardingAnchorComponent")}
    for actor, anchor in level.carriers("OnboardingAnchorComponent"):
        if not tag(anchor, "anchor_tag"):
            book.wrong(actor, "Anchor Tag est vide", "Composant Onboarding Anchor > Anchor Tag")
    wanted = [("Console.Main", "le tableau de bord"), ("Console.Intercom", "la console d'interphone"), ("Console.Dispatch", "la table de répartition"),
              ("Screen.Map", "l'écran de la carte"), ("Mess", "la table du mess"), ("Locker.First", "le premier casier")]
    lost = [(n, where) for n, where in wanted if "Onboarding.Anchor." + n not in anchors]
    if lost:
        book.absent("Repères du tutoriel : %s" % ", ".join(where for _, where in lost),
                    "Sur chacun, un composant Onboarding Anchor (%s) et une petite lampe avec le Component Tag OnboardingHighlight"
                    % ", ".join("Onboarding.Anchor." + n for n, _ in lost))
    else:
        book.ok("Repères du tutoriel")


# ---- 7. Loot, creatures, growth ------------------------------------------------------------------------------------------

def loot(level, book):
    boxes = level.find("LootContainer")
    if not boxes:
        book.absent("Casiers à fouiller", "Poser des Blueprints enfants de Loot Container dans les zones visitées. Une zone sans casier n'a pas de vivres à ramener")
        return
    book.ok("Casiers à fouiller : %d" % len(boxes))
    volumes = level.find("ZoneVolume")
    for box in boxes:
        by_zone = prop(box, "use_zone_distribution")
        if by_zone and not tag(box, "zone") and all(level.inside(v, box) is False for v in volumes):
            book.wrong(box, "Sans zone : il sera vide", "Remplir Zone, ou l'entourer d'un Zone Volume")
        if not by_zone and not prop(box, "loot_table") and not prop(box, "fixed_items"):
            book.wrong(box, "Rien dedans", "Cocher Use Zone Distribution, ou choisir une Loot Table")
        if not has_mesh(prop(box, "body_mesh")):
            book.advice("%s n'a pas de mesh" % name_of(box), "Utiliser un Blueprint enfant avec ses meshes", box)


def creatures(level, book):
    found = level.carriers("CreatureComponent")
    if not found:
        book.absent("Créatures", "Poser un BP_Creature_* (20-Blueprints), jamais dans la salle de commandes, avec un Creature Territory Volume")
    for actor, creature in found:
        if not prop(creature, "archetype"):
            book.wrong(actor, "Archetype est vide : elle ne fait rien", "Composant Creature > Archetype : DA_Creature_*")
        if not prop(creature, "territory"):
            book.advice("%s n'a pas de territoire" % name_of(actor), "Composant Creature > Territory : un Creature Territory Volume", actor)
    for volume in level.find("CreatureTerritoryVolume"):
        zone_field(book, volume, volume, "zone_tag", "Zone Tag")
    walkers = [a for a, _ in found] + level.find("ServiceAutomaton") + level.find("CreatureNestSite")
    if walkers and not level.find("NavMeshBoundsVolume"):
        book.wrong(walkers[0], "Pas de Nav Mesh Bounds Volume : personne ne peut marcher", "En poser un sur toute la zone jouable, touche P pour voir le sol navigable")
    elif found:
        book.ok("Créatures : %d" % len(found))


def nests(level, book):
    sites = level.find("CreatureNestSite")
    if not sites:
        book.absent("Sites de nids", "Poser des Creature Nest Site dans des coins sombres (gaines, chambre froide), Starting Nest pour un nid dès le départ")
        return
    book.ok("Sites de nids : %d" % len(sites))
    volumes = level.find("ZoneVolume")
    for site in sites:
        if not tag(site, "zone_tag") and all(level.inside(v, site) is False for v in volumes):
            book.wrong(site, "Sans zone : aucun nid ne viendra ici", "Remplir Zone Tag, ou l'entourer d'un Zone Volume")


def growth(level, book):
    hearts = level.find("GrowthHeart")
    if not hearts:
        book.absent("Cœurs de végétation", "Poser un BP_GrowthHeart dans les gaines, Heart Id = Heart.Ducts, tag d'acteur Zone.Technical.Ducts (Docs/Vegetation)")
    else:
        book.ok("Cœurs de végétation : %d" % len(hearts))
    for heart in hearts:
        if text(prop(heart, "heart_id")) not in ("Heart.Ducts", "Heart.Hydroponics"):
            book.advice("%s : Heart Id inconnu" % name_of(heart), "Heart.Ducts ou Heart.Hydroponics", heart)
    for cls in ("GrowthHeart", "GrowthObstruction", "GrowthBreach"):
        for actor in level.find(cls):
            part = prop(actor, "growth")
            if not tag(part, "area_tag") and not any(str(t).startswith("Zone.") for t in prop(actor, "tags") or []):
                book.wrong(actor, "Sans zone : elle ne pousse jamais", "Actor > Tags : ajouter la zone (ex. Zone.Technical.Ducts), ou Area Tag du composant Growth")
    for breach in level.find("GrowthBreach"):
        if not tags(breach, "link_tags"):
            book.advice("%s ne mène nulle part" % name_of(breach), "Link Tags : celui de la trappe derrière, ou un tag Shortcut.*", breach)


def farm(level, book):
    beds, panels = level.find("HydroponicBed"), level.find("HydroponicControlPanel")
    if not beds and not panels:
        book.absent("Serre", "Dans la zone %s : un Hydroponic Control Panel et %d Hydroponic Bed, Bed Index de 0 à %d (Docs/Vivres)" % (FARM, FARM_BEDS, FARM_BEDS - 1))
        return
    if not panels:
        book.lacks("Pupitre de la serre", "Poser un Hydroponic Control Panel, Zone = %s : sans lui, seule une équipe peut la relancer" % FARM)
    for actor in beds + panels:
        if zone_field(book, actor, actor, example=FARM) and not under(tag(actor, "zone"), FARM):
            book.wrong(actor, "Aucune serre dans %s" % tag(actor, "zone"), "Zone : %s, ou ajouter une ferme dans Project Settings > Hydroponics" % FARM)
    for panel in panels:
        if not has_mesh(prop(panel, "mesh")):
            book.wrong(panel, "Pas de mesh : invisible", "Composant Mesh : un pupitre ou une armoire")
    seen = {}
    for bed in beds:
        index = prop(bed, "bed_index")
        if not has_mesh(prop(bed, "tray")) or not has_mesh(prop(bed, "plants")):
            book.wrong(bed, "Bac ou plantes sans mesh", "Composants Tray (le bac) et Plants (les plantes, à leur taille mûre)")
        if index is None:
            continue
        if not 0 <= index < FARM_BEDS:
            book.wrong(bed, "Bed Index %s n'existe pas" % index, "Bed Index : de 0 à %d" % (FARM_BEDS - 1))
        elif index in seen:
            book.wrong(bed, "Même Bed Index que %s : ils montrent le même bac" % name_of(seen[index]), "Donner à chacun son numéro, de 0 à %d" % (FARM_BEDS - 1))
        else:
            seen[index] = bed
    if beds and len(seen) < FARM_BEDS:
        book.advice("%d bacs posés sur %d" % (len(seen), FARM_BEDS), "Les autres poussent quand même, mais seule une équipe peut les récolter")
    if beds and panels:
        book.ok("Serre : %d bacs" % len(beds))


def hiding(level, book):
    spots = level.carriers("HidingSpotComponent")
    if not spots:
        book.absent("Cachettes", "Poser un Hiding Spot (casier, dessous de lit) sur le trajet des créatures, deux ou trois par zone (Docs/Discretion)")
    else:
        book.ok("Cachettes : %d" % len(spots))
    for actor, spot in spots:
        if isinstance(actor, level.cls("HidingSpot")) and not has_mesh(prop(actor, "body")) and not has_mesh(prop(actor, "door")):
            book.advice("%s est invisible" % name_of(actor), "Composant Body : un casier. Sans mesh, entourer un meuble déjà posé", actor)
    props = level.find("ThrowableProp")
    if not props:
        book.absent("Objets à lancer", "Poser quelques Throwable Prop près des cachettes : des boîtes, une bouteille (Breaks coché)")
    else:
        book.ok("Objets à lancer : %d" % len(props))
    for prop_actor in props:
        kind = prop(prop_actor, "kind")
        if kind is not None and prop(kind, "loudness") == 0.0:
            book.wrong(prop_actor, "Il tombe sans bruit : il n'attire rien", "Kind > Loudness : 0.6")


# ---- 8. Space ------------------------------------------------------------------------------------------------------------

def space(level, book):
    volumes, panels = level.find("ZeroGravityVolume"), level.find("GravityGeneratorPanel")
    if volumes:
        book.ok("Volumes de gravité : %d" % len(volumes))
    else:
        book.absent("Gravité instable", "Poser un Zero Gravity Volume autour des salles, Area Tag = la zone, et un Gravity Generator Panel pour la réparer")
    for volume in volumes:
        zone_field(book, volume, volume, "area_tag", "Area Tag")
    for panel in panels:
        if not tags(panel, "zones"):
            book.wrong(panel, "Zones est vide", "Zones : la zone dont il rétablit la gravité")
    areas = {tag(v, "area_tag") for v in volumes} - {""}
    held = {z for p in panels for z in tags(p, "zones")}
    for area in sorted(a for a in areas if not any(under(a, z) for z in held)):
        book.advice("Rien ne répare la gravité de %s" % area, "Poser un Gravity Generator Panel, Zones = %s" % area)
    rigs = level.find("PlanetWeatherRig")
    if not rigs:
        book.absent("Météo de Saturne", "Dans la console, niveau ouvert : py planet_weather_setup.py --place, puis sauver")
    for rig in rigs:
        if not prop(rig, "planet") and not text(prop(rig, "planet_tag")):
            book.wrong(rig, "Planet est vide", "Planet : l'acteur de Saturne")
        else:
            book.ok("Météo de Saturne")


# ---- 9. People, service, metro ----------------------------------------------------------------------------------------------

SUSPECTS = ["Vandermeer", "Lenoir", "Massa", "Roux", "Brandt", "Meridian"]


def sabotage(level, book):
    sites, boards, cards = level.find("SabotageSite"), level.find("SabotageBoard"), level.find("SabotageSuspectCard")
    if not (sites or boards or cards):
        book.absent("Enquête de sabotage", "Poser des Sabotage Site (Zone, Clue Spot), un Sabotage Evidence Board et six Sabotage Suspect Card (Docs/Sabotage)")
        return
    for site in sites:
        zone_field(book, site, site)
    if not sites:
        book.wrong((boards + cards)[0], "Aucun Sabotage Site : le saboteur ne peut rien faire", "En poser sur des armoires électriques, Zone remplie")
    if not boards:
        book.advice("Pas de tableau d'enquête", "Poser un Sabotage Evidence Board dans la salle de commandes")
    names = [text(prop(c, "suspect_id")) for c in cards]
    for card, name in zip(cards, names):
        if name not in SUSPECTS:
            book.wrong(card, "Suspect Id inconnu (%s)" % (name or "vide"), "Un de : %s" % ", ".join(SUSPECTS))
    lost = [n for n in SUSPECTS if n not in names]
    if lost:
        book.advice("Cartes de suspects manquantes : %s" % ", ".join(lost), "Une Sabotage Suspect Card par suspect, à côté du tableau")
    elif sites and boards:
        book.ok("Enquête de sabotage")


def story(level, book):
    """Pages and terminals of the story (ship_story/table.py)."""
    pages = level.find("StoryDocument")
    known = {f["id"]: f for f in story_table.FRAGMENTS}
    to_place = [f for f in story_table.FRAGMENTS if f["kind"] in story_table.PLACED]
    screens = {asset_name(prop(t, "definition")) for t in level.find("TerminalActor")}
    # The engineering terminal is part of the story, and of older guides: alone, it does not start this list.
    stations = ["Engineering"] + [t["id"] for t in story_terminals.TERMINALS]
    if not pages and not any("DA_Terminal_" + s in screens for s in stations[1:]):
        book.absent("Histoire du vaisseau", "Poser des Story Document (Fragment Id, un mesh de papier) et les cinq terminaux de l'histoire, zone par zone (Docs/Histoire)")
        return
    placed = {}
    for page in pages:
        name = text(prop(page, "fragment_id"))
        if name not in known:
            book.wrong(page, "Fragment Id inconnu (%s)" % (name or "vide"), "Un identifiant du tableau de Docs/Histoire, ex. b_notebook")
            continue
        if known[name]["kind"] not in story_table.PLACED:
            book.wrong(page, "%s ne se pose pas dans le niveau" % name, "Il se trouve sur un terminal ou vient tout seul : choisir un autre fragment")
        elif name in placed:
            book.advice("%s est posé deux fois" % name, "Garder le meilleur endroit", page)
        placed[name] = page
        if not has_mesh(prop(page, "mesh")):
            book.wrong(page, "Pas de mesh : la page est invisible", "Composant Mesh : une feuille, un carnet, un enregistreur")
    needed = {name for thread in story_table.THREADS for name in thread["must"]}
    lost = [f["id"] for f in to_place if f["id"] not in placed]
    vital = [name for name in lost if name in needed]
    if vital:
        book.advice("Pages indispensables pas encore posées : %s" % ", ".join(vital), "Sans elles, une question du dossier ne peut pas être conclue (Docs/Histoire)")
    if len(lost) > len(vital):
        book.advice("Autres pages à poser : %s" % ", ".join(n for n in lost if n not in needed), "Docs/Histoire dit dans quelle zone")
    missing = [s for s in stations if "DA_Terminal_" + s not in screens]
    if missing:
        book.advice("Terminaux de l'histoire pas encore posés : %s" % ", ".join(missing), "BP_Terminal, Definition = DA_Terminal_<nom>, un Terminal Id à lui")
    if not lost and not missing:
        book.ok("Histoire du vaisseau")


def people(level, book):
    survivors = level.carriers("SurvivorComponent")
    if not survivors:
        book.absent("Survivants barricadés", "Un Blueprint de PNJ avec un Survivor Component, et un Survivor Intercom à sa porte (Docs/Sabotage)")
    for actor, part in survivors:
        if not prop(part, "definition"):
            book.wrong(actor, "Definition est vide", "Composant Survivor > Definition : DA_Survivor_*")
        if not prop(part, "hideout_door"):
            book.advice("%s n'a pas de porte" % name_of(actor), "Composant Survivor > Hideout Door", actor)
    for phone in level.find("SurvivorIntercom"):
        if not prop(phone, "survivor") and not text(prop(phone, "survivor_id")):
            book.wrong(phone, "Relié à personne", "Survivor : le PNJ derrière la porte")
        zone_field(book, phone, phone)

    sites, directors = level.find("CrewRescueSite"), level.find("CrewRescueDirector")
    if not sites and not directors:
        book.absent("Équipiers à secourir", "Un Crew Rescue Director (Roster), des Crew Rescue Site dans des pièces fermées (Docs/Ambiance)")
    elif not directors:
        book.wrong(sites[0], "Pas de Crew Rescue Director : personne n'apparaît", "En poser un dans le niveau et remplir Roster")
    for director in directors:
        if not prop(director, "roster"):
            book.wrong(director, "Roster est vide", "Roster : un Crew Roster qui liste les équipiers perdus")
        if not sites:
            book.wrong(director, "Aucun Crew Rescue Site", "En poser dans des pièces fermées")
        if not any("Crew.RallyPoint" in [str(t) for t in prop(a, "tags") or []] for a in level.actors):
            book.advice("Les équipiers sauvés ne savent pas où aller", "Actor > Tags : Crew.RallyPoint sur un acteur de la salle de commandes", director)
    for site in sites:
        if not prop(site, "room_door"):
            book.advice("%s n'a pas de porte à ouvrir" % name_of(site), "Room Door : une porte avec un composant Access Lock", site)

    for spot in level.find("CrewMomentSpot"):
        if not prop(spot, "activity"):
            book.wrong(spot, "Activity est vide", "Choisir l'activité : repas, musique, souvenir, sommeil")


def service(level, book):
    machines = level.find("ServiceAutomaton") + level.find("ServiceDispenser")
    if not machines:
        book.absent("Automates et distributeurs", "Poser un Service Automaton ou un Service Dispenser, Profile et Power Zone remplis (Docs/Automates)")
    for machine in machines:
        part = prop(machine, "service")
        if not prop(part, "profile"):
            book.wrong(machine, "Profile est vide", "Composant Service > Profile")
        if not tag(part, "power_zone") and not prop(part, "track_zone_from_location"):
            book.advice("%s ignore les coupures de courant" % name_of(machine), "Composant Service > Power Zone", machine)
    for shop in level.find("ShopKiosk"):
        if not prop(shop, "catalog"):
            book.wrong(shop, "Catalog est vide : rien à vendre", "Catalog : un Shop Catalog")
    if level.cls("RemoteTerminal"):
        posts, drones = level.find("RemoteTerminal"), level.find("SpiderDrone")
        if not posts and not drones:
            book.absent("Drone araignée", "Poser BP_RemoteTerminal et BP_SpiderDrone (Docs/Telepilotage)")
        elif not posts:
            book.wrong(drones[0], "Pas de poste pour le piloter", "Poser BP_RemoteTerminal")


def metro(level, book):
    lines, stations = level.carriers("MetroLineComponent"), level.find("MetroStation")
    if not lines:
        book.absent("Métro", "Voir Docs/MiseEnPlace, étape 9 (la ligne 1 est déjà dans L_TestProcedural1)")
        return
    named = True
    for actor, line in lines:
        if not text(prop(line, "line_id")):
            named = False
            book.advice("%s n'a pas de Line Id : ce métro ignore les pannes et les aiguillages du réseau" % name_of(actor), "Line Id = l1 pour la ligne 1", actor)
    for station in stations:
        if not text(prop(station, "station_id")):
            named = False
            book.advice("%s n'a pas de Station Id" % name_of(station), "Station Id : celui du plan (Docs/ShipMap), ex. g_cen", station)
    if named:
        book.ok("Métro relié au réseau")


# ---- Streaming ------------------------------------------------------------------------------------------------------------------

def streamed(level):
    """Actors the game looks for all over the level, that streaming would hide when the player is far."""
    found = {}
    for actor in [a for cls in ALWAYS_LOADED for a in level.find(cls)] + [a for a, _ in level.carriers("MissionObjectiveComponent")]:
        if level.streams(actor):
            found[id(actor)] = actor
    return list(found.values())


def streaming(level, book):
    if not level.partitioned:
        return
    for actor in streamed(level):
        parent = actor.get_attach_parent_actor()
        if parent:
            book.wrong(actor, "Déchargé quand le joueur est loin, et attaché à %s" % name_of(parent),
                       "Le détacher, puis décocher World Partition > Is Spatially Loaded")
        else:
            book.wrong(actor, "Déchargé quand le joueur est loin : le jeu fait comme s'il n'existait pas",
                       "Décocher World Partition > Is Spatially Loaded (pour tous d'un coup : py check_level.py --fix-streaming)")


def stay_loaded(level):
    """Unticks Is Spatially Loaded on them. Undone with Ctrl+Z, not saved. Names of the actors changed."""
    changed = []
    with unreal.ScopedEditorTransaction("Garder chargés les acteurs de mission"):
        for actor in streamed(level):
            if actor.get_attach_parent_actor():
                continue
            actor.modify()
            actor.set_editor_property("is_spatially_loaded", False)
            changed.append(name_of(actor))
    return changed


STEPS = [
    (1, "La boucle minimum", [content, game_mode, control_room, dashboard, substation, repair_points, streaming]),
    (2, "Mort et relève", [death]),
    (3, "Zones", [zones]),
    (4, "Les missions qui s'enchaînent", [campaign]),
    (5, "Raccourcis", [shortcuts]),
    (6, "Équiper la salle de commandes", [equipment]),
    (7, "Casiers, créatures, cachettes, végétation, serre", [loot, creatures, hiding, nests, growth, farm]),
    (8, "Gravité et météo", [space]),
    (9, "Survivants, histoire, automates, métro", [sabotage, story, people, service, metro]),
]
