"""The "Millionnaires" menu of the editor's main menu bar. Added at start by init_unreal.py."""
import unreal

OWNER = "MillionnairesGameSetup"
ENTRIES = [
    ("Content", "SetupContent", "Créer tout le contenu du jeu", "Lance tous les scripts de contenu dans l'ordre. Ne refait pas ce qui existe.",
     "from game_setup import menu; menu.content()"),
    ("Content", "SetupGallery", "Reconstruire la galerie de test", "Sauver d'abord le niveau ouvert : la galerie le remplace à l'écran.", "py:tg_build.py"),
    ("Level", "CheckLevel", "Vérifier le niveau ouvert", "Ce qui manque ou est mal réglé, avec le geste à faire. Ne change rien.",
     "from game_setup import menu; menu.level()"),
    ("Level", "SelectLevel", "Sélectionner les acteurs à corriger", "Vérifie, puis sélectionne les acteurs mal réglés.",
     "from game_setup import menu; menu.level(select=True)"),
]


def tell(message):
    unreal.EditorDialog.show_message("Millionnaires", message, unreal.AppMsgType.OK)


def content():
    from . import runner
    results = runner.run()
    if results is None:
        tell("\n".join(runner.blockers()) or "Rien n'a été lancé.")
        return
    bad = [name for name in results if results[name]]
    tell("%d scripts lancés, %d à regarder%s\n\nDétail dans l'Output Log et dans Saved/MiseEnPlace/contenu.txt."
         % (len(results), len(bad), " : " + ", ".join(bad) if bad else "."))


def level(select=False):
    from . import checker
    done = checker.run(select=[] if select else None)
    if done is None:
        tell("Arrêter le Play, puis relancer.")
        return
    entries, (sentence, _) = done
    todo = [e for e in entries if e.number]
    lines = [e.line() for e in todo[:8]]
    if len(todo) > 8:
        lines.append("... et %d autre(s)." % (len(todo) - 8))
    tell("\n\n".join([sentence] + lines + ["Tout le détail : Output Log et Saved/MiseEnPlace/niveau.txt."]))


def add():
    menus = unreal.ToolMenus.get()
    # extend_menu also works when the editor has not built its menu bar yet.
    bar = menus.find_menu("LevelEditor.MainMenu") or menus.extend_menu("LevelEditor.MainMenu")
    menu = bar.add_sub_menu(OWNER, "Millionnaires", "Millionnaires", "Millionnaires")
    menu.add_section("Content", "Contenu")
    menu.add_section("Level", "Niveau")
    for section, name, label, tip, command in ENTRIES:
        entry = unreal.ToolMenuEntry(name=name, type=unreal.MultiBlockType.MENU_ENTRY)
        entry.set_label(label)
        entry.set_tool_tip(tip)
        if command.startswith("py:"):
            command = "import unreal; unreal.PythonScriptLibrary.execute_python_command('%s')" % command[3:]
        entry.set_string_command(unreal.ToolMenuStringCommandType.PYTHON, "", command)
        menu.add_menu_entry(section, entry)
    menus.refresh_all_widgets()
