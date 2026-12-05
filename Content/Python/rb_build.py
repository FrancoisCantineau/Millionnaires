"""Unreal console: py rb_build.py <spec id> [--here]"""
import importlib
import sys

import room_builder.common
import room_builder.builder

importlib.reload(room_builder.common)
importlib.reload(room_builder.builder)

args = [a for a in sys.argv[1:] if not a.startswith("--")]
if not args:
    raise SystemExit("Usage: py rb_build.py <spec id> [--here]")
room_builder.builder.run(args[0], here="--here" in sys.argv)
