#!/usr/bin/env python3
"""The automatic tests of the game (GameCheck.*) and their French titles (Tools/GameTests/titles.py) match.

Also: class names and test names are unique, a test file is inside #if WITH_DEV_AUTOMATION_TESTS, and
nothing outside of a Tests folder uses the test world.

Usage: python3 Tools/CodeChecks/check_game_tests.py [repo root]
"""
import glob, os, re, sys

root = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, os.path.join(root, 'Tools', 'GameTests'))
from titles import SYSTEMS, TITLES

problems = []
tests, classes = {}, {}
for path in glob.glob(os.path.join(root, 'Plugins', '*', 'Source', '**', '*.cpp'), recursive=True):
    with open(path, encoding='utf-8-sig', errors='replace') as handle:
        text = handle.read()
    short = os.path.relpath(path, root)
    in_tests = '/Tests/' in path.replace(os.sep, '/')
    if 'Testing/GameTestWorld.h' in text and not in_tests and not short.replace(os.sep, '/').endswith('Private/Testing/GameTestWorld.cpp'):
        problems.append(f'{short}: only files in a Tests folder may use the test world')
    if not in_tests:
        continue
    code = re.sub(r'#include[^\n]*\n|\s', '', text)
    if not code.startswith('#ifWITH_DEV_AUTOMATION_TESTS') or not re.search(r'#endif(//WITH_DEV_AUTOMATION_TESTS)?$', code):
        problems.append(f'{short}: everything after the first include must be inside #if WITH_DEV_AUTOMATION_TESTS')
    for cls, name in re.findall(r'IMPLEMENT_SIMPLE_AUTOMATION_TEST\(\s*(\w+)\s*,\s*"([^"]+)"', text):
        if not re.fullmatch(r'GameCheck\.\w+\.\w+', name):
            problems.append(f'{short}: "{name}" must be GameCheck.<System>.<Case>')
        for seen, key in ((tests, name), (classes, cls)):
            if key in seen:
                problems.append(f'{short}: {key} already in {seen[key]}')
            seen[key] = short
        if not re.search(r'bool\s+%s::RunTest\(' % cls, text):
            problems.append(f'{short}: {cls} has no RunTest')
for name in sorted(set(tests) - set(TITLES)):
    problems.append(f'{tests[name]}: {name} has no French title in Tools/GameTests/titles.py')
for name in sorted(set(TITLES) - set(tests)):
    problems.append(f'Tools/GameTests/titles.py: {name} does not exist in the code')
for system in sorted({name.split('.')[1] for name in TITLES} ^ set(SYSTEMS)):
    problems.append(f'Tools/GameTests/titles.py: system {system} is in one list only')
print('\n'.join(problems) if problems else f'{len(tests)} automatic tests, all with a title.')
sys.exit(1 if problems else 0)
