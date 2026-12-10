"""Builds (or rebuilds) the test gallery /Game/40-Levels/Test/L_TestGallery: one bay per system.

Editor console:  py tg_build.py            (rebuild and save)
                 py tg_build.py --nosave   (rebuild only)
Plan, checks and console commands: Docs/TestGallery/README.md. Report: Saved/TestGallery/report.txt.
"""
import importlib
import sys

import test_gallery.util
import test_gallery.bays_world
import test_gallery.bays_systems
import test_gallery.build

for m in (test_gallery.util, test_gallery.bays_world, test_gallery.bays_systems, test_gallery.build):
    importlib.reload(m)

test_gallery.build.run(save="--nosave" not in sys.argv)
