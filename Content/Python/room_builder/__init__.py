"""Room Builder: builds ship rooms in the Unreal editor from JSON specs.

Offline authoring tool (not runtime procedural): every result is a normal level that can be edited by hand.

Entry points (Unreal console, Python plugin enabled):
    py rb_survey.py                    -> Saved/RoomBuilder/kit_survey.json (sizes and roles of the pack meshes)
    py rb_build.py substation_b        -> builds specs/substation_b.json in a new level
    py rb_build.py substation_b --here -> builds it in the level currently open
"""
