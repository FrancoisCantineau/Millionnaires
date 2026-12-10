"""Unreal console: py terminals_content.py [--dry] [--overwrite]

Creates an EXAMPLE retro terminal (no level is touched):
  /Game/30-Game_Settings/Data/Terminals/DA_Terminal_Engineering   engineering terminal of deck 2
  /Game/20-Blueprints/Terminals/BP_Terminal                        terminal actor (put a mesh on Body)

What the example shows (Docs/Terminaux/README.md):
  - mails readable by anyone (one hints at the night shift, a sabotage lead);
  - Brandt's PERSONAL FOLDER locked by a password the player must find in the world
    (Knowledge.Code.BrandtFiles: photo of his boat "Calypso" 2187 on his desk, see the doc);
  - inside, a note gives the password of his engineering ACCOUNT (Knowledge.Code.BrandtAccount);
  - logged in as Brandt (right Terminal.Right.Engineering): power of deck 2 (cut, restore,
    take the power of the shops to light deck 2), gravity of the cargo hold, doors and cameras
    (links "Door", "Armory", "Cam1", "Cam2" set on the placed actor).

Existing assets are left alone unless --overwrite. Output Log, LogPython, prefix [terminals].
"""
import re
import sys

import unreal

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

DATA_DIR = "/Game/30-Game_Settings/Data/Terminals"
BP_DIR = "/Game/20-Blueprints/Terminals"

report = []
failures = []


def log(msg):
    unreal.log("[terminals] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[terminals] ! " + msg)
    failures.append(msg)


# --------------------------------------------------------------------------------------------
# Helpers (same as sabotage_content.py)
# --------------------------------------------------------------------------------------------
def pythonize(name):
    if len(name) > 1 and name[0] == "b" and name[1].isupper():
        name = name[1:]
    name = re.sub(r"(?<=[a-z0-9])([A-Z])", r"_\1", name)
    return name.lower()


def setp(obj, name, value):
    for candidate in (name, pythonize(name)):
        try:
            obj.set_editor_property(candidate, value)
            return True
        except Exception:
            continue
    fail("cannot set %s.%s" % (type(obj).__name__, name))
    return False


def tag(name):
    t = unreal.GameplayTag()
    try:
        if t.import_text('(TagName="%s")' % name):
            return t
    except Exception:
        pass
    fail("gameplay tag %s could not be built (is it in Config/Tags?)" % name)
    return unreal.GameplayTag()


def tags(*names):
    c = unreal.GameplayTagContainer()
    if not names:
        return c
    text_value = "(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)
    try:
        if c.import_text(text_value):
            return c
    except Exception:
        pass
    fail("tag container %s could not be built" % (names,))
    return unreal.GameplayTagContainer()


def text(s):
    return unreal.Text(s)


def make_asset(directory, name, cls):
    path = "%s/%s" % (directory, name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        if not OVERWRITE:
            log("  = %s exists (use --overwrite to rebuild)" % path)
            return None
        asset = unreal.load_asset(path)
        if asset:
            return asset
    if DRY:
        log("  + would create %s" % path)
        return None
    factory = unreal.DataAssetFactory()
    try:
        factory.set_editor_property("data_asset_class", cls)
    except Exception:
        pass
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, directory, cls, factory)
    if not asset:
        fail("could not create %s" % path)
    return asset


def save(asset):
    if asset and not DRY:
        unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)


def load(path):
    obj = unreal.load_asset(path)
    if not obj and not DRY:
        fail("missing asset %s" % path)
    return obj


def new(cls, outer, **props):
    obj = unreal.new_object(cls, outer)
    for k, v in props.items():
        setp(obj, k, v)
    return obj


def kind(name):
    return getattr(unreal.TerminalEntryKind, name)


def lock(code="", knowledge=None, rights=(), hint="", lock_id=None, attempts=3, lockout=30.0):
    l = unreal.TerminalLock()
    setp(l, "Code", code)
    if knowledge:
        setp(l, "CodeKnowledge", tag(knowledge))
    if rights:
        setp(l, "RequiredRights", tags(*rights))
    if hint:
        setp(l, "Hint", text(hint))
    if lock_id:
        setp(l, "LockId", lock_id)
    setp(l, "MaxAttempts", attempts)
    setp(l, "LockoutSeconds", lockout)
    return l


def command(cmd, target=None, target_b=None, link=None, floor=-1):
    c = unreal.TerminalCommand()
    setp(c, "Command", tag(cmd))
    if target:
        setp(c, "Target", tag(target))
    if target_b:
        setp(c, "TargetB", tag(target_b))
    if link:
        setp(c, "Link", link)
    setp(c, "Floor", floor)
    return c


def entry(label, k, target=None, cmd=None, lck=None, confirm="", revealed_by=None):
    e = unreal.TerminalEntry()
    setp(e, "Label", text(label))
    setp(e, "Kind", kind(k))
    if target:
        setp(e, "Target", target)
    if cmd is not None:
        setp(e, "Command", cmd)
    if lck is not None:
        setp(e, "Lock", lck)
    if confirm:
        setp(e, "Confirm", text(confirm))
    if revealed_by:
        setp(e, "RevealedByKnowledge", tag(revealed_by))
    return e


def page(pid, title, body, entries, lck=None, back=True):
    p = unreal.TerminalPage()
    setp(p, "Id", pid)
    setp(p, "Title", text(title))
    setp(p, "Body", text(body))
    setp(p, "Entries", entries)
    if lck is not None:
        setp(p, "Lock", lck)
    setp(p, "bAddBackEntry", back)
    return p


def document(did, title, sender, date, body, teaches=(), lck=None):
    d = unreal.TerminalDocument()
    setp(d, "Id", did)
    setp(d, "Title", text(title))
    setp(d, "From", text(sender))
    setp(d, "Date", text(date))
    setp(d, "Body", text(body))
    if teaches:
        setp(d, "Teaches", tags(*teaches))
    if lck is not None:
        setp(d, "Lock", lck)
    return d


def account(aid, user, display, password_knowledge, password, rights, home=None):
    a = unreal.TerminalAccount()
    setp(a, "Id", aid)
    setp(a, "UserName", user)
    setp(a, "DisplayName", text(display))
    setp(a, "Password", lock(code=password, knowledge=password_knowledge))
    setp(a, "Rights", tags(*rights))
    if home:
        setp(a, "HomePage", home)
    return a


ENG = "Terminal.Right.Engineering"


def build_engineering():
    asset = make_asset(DATA_DIR, "DA_Terminal_Engineering", unreal.TerminalDefinition)
    if not asset:
        return
    setp(asset, "SystemName", text("MERIDIAN OS 4.1 - INGENIERIE PONT 2"))
    setp(asset, "BootLines", [
        text("MERIDIAN BIOS V2.03 (C) ORION CRUISE LINES"),
        text("MEMOIRE ........ 640K OK"),
        text("LIAISON RESEAU . STATION ENG-04"),
        text("CHARGEMENT DU SYSTEME..."),
    ])
    setp(asset, "StartPage", "main")

    pages = [
        page("main", "STATION ENG-04", "Bienvenue sur le reseau technique du pont 2.\nToute action est journalisee.", [
            entry("Messagerie", "PAGE", target="mail"),
            entry("Fichiers personnels - H. Brandt", "PAGE", target="brandt"),
            entry("Distribution electrique", "PAGE", target="power"),
            entry("Gravite artificielle", "PAGE", target="gravity"),
            entry("Portes et cameras", "PAGE", target="security"),
            entry("Etat du vaisseau", "COMMAND", cmd=command("Terminal.Command.Ship.Incidents")),
            entry("Se connecter", "LOGIN"),
            entry("Se deconnecter", "LOGOUT"),
            entry("Quitter", "EXIT"),
        ], back=False),
        page("mail", "MESSAGERIE", "", [
            entry("Coupures tournantes", "DOCUMENT", target="mail_cuts"),
            entry("Re: journal de nuit", "DOCUMENT", target="mail_night"),
            entry("Inventaire infirmerie", "DOCUMENT", target="mail_massa"),
        ]),
        # The folder the player must open with a password found in the world.
        page("brandt", "DOSSIER PERSONNEL - H. BRANDT", "Documents prives. Ne pas copier.", [
            entry("aide-memoire.txt", "DOCUMENT", target="brandt_memo"),
            entry("lettre_non_envoyee.txt", "DOCUMENT", target="brandt_letter"),
        ], lck=lock(code="CALYPSO2187", knowledge="Knowledge.Code.BrandtFiles",
                    hint="Ce qui compte le plus. Nom + annee.", lock_id="eng04.brandt")),
        page("power", "DISTRIBUTION ELECTRIQUE", "Pont 2. Les delestages sont journalises.", [
            entry("Pont 2 - cabines", "COMMAND", cmd=command("Terminal.Command.Ship.Power.Toggle", target="Zone.Quarter.Deck2"),
                  confirm="Basculer l'alimentation du pont 2 ?"),
            entry("Deriver le courant des boutiques vers le pont 2", "COMMAND",
                  cmd=command("Terminal.Command.Ship.Power.Reroute", target="Zone.Quarter.Deck2", target_b="Zone.Passenger.Shops"),
                  confirm="Les boutiques passeront dans le noir. Continuer ?"),
            entry("Retablir le pont 2", "COMMAND", cmd=command("Terminal.Command.Ship.Power.Restore", target="Zone.Quarter.Deck2")),
        ], lck=lock(rights=(ENG,))),
        page("gravity", "GRAVITE ARTIFICIELLE", "Plaques de la soute. Attention aux charges non arrimees.", [
            entry("Soute - couper la gravite", "COMMAND", cmd=command("Terminal.Command.Gravity.Off", target="Zone.Cargo"),
                  confirm="Tout ce qui n'est pas arrime va flotter. Confirmer ?"),
            entry("Soute - retablir la gravite", "COMMAND", cmd=command("Terminal.Command.Gravity.Normal", target="Zone.Cargo")),
        ], lck=lock(rights=(ENG,))),
        page("security", "PORTES ET CAMERAS", "", [
            entry("Camera coursive", "CAMERA", target="Cam1"),
            entry("Camera local technique", "CAMERA", target="Cam2"),
            entry("Porte de la coursive", "COMMAND", cmd=command("Terminal.Command.Ship.Door.Open", link="Door")),
            entry("Armurerie - deverrouiller", "COMMAND", cmd=command("Terminal.Command.Access.Unlock", link="Armory"),
                  lck=lock(rights=("Terminal.Right.Security",))),
        ]),
    ]
    setp(asset, "Pages", pages)

    docs = [
        document("mail_cuts", "Coupures tournantes", "H. BRANDT, CHEF MECANICIEN", "J+212 08:40",
                 "A tous,\n\nLe reacteur ne tient plus la charge. Je coupe le pont 2 la nuit. "
                 "Si vous avez besoin de lumiere, prenez-la aux boutiques, plus personne n'y va.\n\nH.B."),
        document("mail_night", "Re: journal de nuit", "MERIDIAN", "J+214 06:00",
                 "Rapport automatique.\n\nOuverture de session BRANDT a 03:12 depuis ENG-04.\n"
                 "Delestage manuel de la sous-station B a 03:19.\n\nAucune anomalie signalee.",
                 teaches=("Knowledge.Clue.Terminal.NightShift",)),
        document("mail_massa", "Inventaire infirmerie", "DR MASSA", "J+213 17:02",
                 "Henrik,\n\nIl manque encore de l'insuline. Je garde la pharmacie fermee. "
                 "Si tu passes, le code est dans mon carnet, pas sur le reseau.\n\nE.M."),
        document("brandt_memo", "aide-memoire.txt", "H. BRANDT", "J+190",
                 "Compte reseau : brandt\nMot de passe : ORPHEE-42\n\nNe pas oublier de le changer. (je ne le changerai pas)",
                 teaches=("Knowledge.Code.BrandtAccount",)),
        document("brandt_letter", "lettre_non_envoyee.txt", "H. BRANDT", "J+205",
                 "Marthe,\n\nLe Calypso doit toujours dormir au port. Quand on rentrera je le repeindrai. "
                 "Je n'ai dit a personne ce qui se passe la nuit dans la sous-station B. Je ne sais pas a qui faire confiance."),
    ]
    setp(asset, "Documents", docs)

    setp(asset, "Accounts", [
        account("brandt", "brandt", "H. BRANDT, CHEF MECANICIEN", "Knowledge.Code.BrandtAccount", "ORPHEE-42", (ENG,), home="power"),
    ])
    setp(asset, "bRequireLogin", False)
    save(asset)
    log("  + DA_Terminal_Engineering")


def build_blueprint():
    path = BP_DIR + "/BP_Terminal"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("  = %s exists" % path)
        return
    if DRY:
        log("  + would create %s" % path)
        return
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.TerminalActor)
    bp = unreal.AssetToolsHelpers.get_asset_tools().create_asset("BP_Terminal", BP_DIR, unreal.Blueprint, factory)
    if not bp:
        fail("could not create %s" % path)
        return
    try:
        cdo = unreal.get_default_object(unreal.EditorAssetLibrary.load_blueprint_class(path))
        definition = unreal.load_asset(DATA_DIR + "/DA_Terminal_Engineering")
        if cdo and definition:
            setp(cdo, "Definition", definition)
    except Exception as exc:
        fail("BP_Terminal default definition: %s" % exc)
    save(bp)
    log("  + BP_Terminal (set a mesh on Body, place it, fill Linked Actors)")


def main():
    for step in (build_engineering, build_blueprint):
        try:
            step()
        except Exception as exc:  # keep going: every step is independent
            fail("%s failed: %s" % (step.__name__, exc))
    log("Done: %d line(s), %d problem(s)%s." % (len(report), len(failures), " (dry run)" if DRY else ""))
    for f in failures:
        unreal.log_warning("[terminals] ! " + f)


main()
