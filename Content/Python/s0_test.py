"""Stage 0 checks in the full editor (Play In Editor). See stage0_builder/tests.py.

UnrealEditor.exe Millionnaires.uproject -ExecCmds="py s0_test.py"
"""
import importlib

import stage0_builder.geom
import stage0_builder.layout
import stage0_builder.build
import stage0_builder.tests

for _m in (stage0_builder.geom, stage0_builder.layout, stage0_builder.build, stage0_builder.tests):
    importlib.reload(_m)
stage0_builder.tests.start()
