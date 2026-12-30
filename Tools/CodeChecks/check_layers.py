#!/usr/bin/env python3
"""Plugin layering (no Unreal needed): keeps reusable plugins reusable.

- No plugin dependency cycle.
- A bridge (Category "Gameplay|Bridges") is never a dependency of another plugin, except of one made only of development modules
  (Type "DeveloperTool": tests, absent from the game).
- A reusable plugin never depends on a plugin specific to this game (GAME_LAYER below), nor on
  the game module.
- No module of a plugin depends on the game module (Source/).
- C++ of a reusable plugin does not name the game ("Millionnaire") outside comments.

Usage: python3 Tools/CodeChecks/check_layers.py [repo root]
"""
import json, os, re, sys

ROOT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..'))
# Plugins that only make sense in Millionnaires (kept reusable as examples, but nothing generic may need them).
GAME_LAYER = {'ShipWorld', 'ShipMission', 'MissionCampaign', 'ShipShortcuts', 'ShipLife', 'CrewRescue'}

def read(p):
    with open(p, 'rb') as f:
        return f.read().decode('utf-8-sig', errors='replace')

plugins = {}
for name in os.listdir(os.path.join(ROOT, 'Plugins')):
    d = os.path.join(ROOT, 'Plugins', name)
    if not os.path.isdir(d):
        continue
    for fn in os.listdir(d):
        if fn.endswith('.uplugin'):
            data = json.loads(read(os.path.join(d, fn)))
            plugins[fn[:-8]] = {'dir': d, 'deps': [p['Name'] for p in data.get('Plugins', [])],
                                'bridge': 'Bridges' in data.get('Category', ''),
                                'dev': bool(data.get('Modules')) and all(m.get('Type') == 'DeveloperTool' for m in data['Modules'])}

game_modules = set()
src = os.path.join(ROOT, 'Source')
if os.path.isdir(src):
    for d, _, fs in os.walk(src):
        game_modules |= {f[:-9] for f in fs if f.endswith('.Build.cs')}

problems = []
for p, info in plugins.items():
    for dep in info['deps']:
        if dep in plugins and plugins[dep]['bridge'] and not info['dev']:
            problems.append(f'{p} depends on the bridge {dep}: bridges are leaves')
        if dep in plugins and plugins[dep]['dev']:
            problems.append(f'{p} depends on {dep}, which is not in the game')
        if dep in GAME_LAYER and not info['bridge'] and p not in GAME_LAYER:
            problems.append(f'{p} (reusable) depends on {dep}, which is specific to this game: go through a bridge')

# cycles
state = {}
def visit(p, path):
    if state.get(p) == 1:
        problems.append('dependency cycle: ' + ' -> '.join(path + [p]))
        return
    if state.get(p) == 2 or p not in plugins:
        return
    state[p] = 1
    for d in plugins[p]['deps']:
        visit(d, path + [p])
    state[p] = 2
for p in plugins:
    visit(p, [])

for p, info in plugins.items():
    for d, _, fs in os.walk(os.path.join(info['dir'], 'Source')):
        for fn in fs:
            full = os.path.join(d, fn)
            if fn.endswith('.Build.cs'):
                text = re.sub(r'//[^\n]*', '', read(full))
                for gm in game_modules:
                    if re.search(r'"%s"' % re.escape(gm), text):
                        problems.append(f'{p}: {fn} depends on the game module {gm}')
            elif fn.endswith(('.h', '.cpp')) and p not in GAME_LAYER and not info['bridge']:
                code = re.sub(r'/\*.*?\*/', '', read(full), flags=re.S)
                code = re.sub(r'//[^\n]*', '', code)
                code = re.sub(r'#\s*pragma[^\n]*', '', code)
                if re.search(r'Millionnaire', code, re.I):
                    problems.append(f'{p}: {os.path.relpath(full, ROOT)} names the game in code')

for line in sorted(set(problems)):
    print(line)
print(f'{len(set(problems))} problem(s), {len(plugins)} plugins checked.')
sys.exit(1 if problems else 0)
