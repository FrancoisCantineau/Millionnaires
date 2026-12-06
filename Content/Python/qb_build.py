"""Builds (or rebuilds) the crew quarters zone /Game/Millionnaires/Maps/Quarters/L_Quarters.

Editor console:  py qb_build.py            (rebuild and save)
                 py qb_build.py --nosave   (rebuild only)
Commandlet:      UnrealEditor-Cmd.exe Millionnaires.uproject -run=pythonscript -script="<path>/qb_build.py"

Everything the builder places is tagged QuartersBuilder and wiped on the next run.
"""
import importlib
import sys

import quarters_builder.kit
import quarters_builder.pieces
import quarters_builder.configs
import quarters_builder.dressing
import quarters_builder.build

for m in (quarters_builder.kit, quarters_builder.pieces, quarters_builder.configs, quarters_builder.dressing,
          quarters_builder.build):
    importlib.reload(m)

quarters_builder.build.run(save="--nosave" not in sys.argv)
