#!/usr/bin/env python3
"""Runs every check of this folder. Exit code 1 if one of them reports something."""
import os, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__))
root = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, '..', '..')
failed = []
for name in sorted(os.listdir(here)):
    if name.startswith('check_') and name.endswith('.py') and name != 'check_all.py':
        print(f'== {name}')
        if subprocess.call([sys.executable, os.path.join(here, name), root]) != 0:
            failed.append(name)
print('FAILED: ' + ', '.join(failed) if failed else 'All checks passed.')
sys.exit(1 if failed else 0)
