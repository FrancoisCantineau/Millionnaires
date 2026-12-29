"""Run by the editor each time it starts: adds the "Millionnaires" menu. Nothing else."""
import unreal

try:
    from game_setup import menu
    menu.add()
except Exception as exc:        # no menu (command line, cook...): the scripts still work from the console
    unreal.log("[Millionnaires] menu not added: %s" % exc)
