"""Checks and captures of L_Quarters in the full editor (Simulate + Play In Editor). See quarters_builder/tests.py.

UnrealEditor.exe Millionnaires.uproject -ExecCmds="py qb_test.py"
"""
import importlib

import quarters_builder.tests

importlib.reload(quarters_builder.tests)
quarters_builder.tests.start()
