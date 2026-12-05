"""Unreal console: py rb_survey.py [/Game/Folder ...]"""
import importlib
import sys

import room_builder.common
import room_builder.survey

importlib.reload(room_builder.common)
importlib.reload(room_builder.survey)

room_builder.survey.run(sys.argv[1:] or None)
