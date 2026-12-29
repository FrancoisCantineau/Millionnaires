#!/usr/bin/env python3
"""What UnrealBuildTool and UnrealHeaderTool refuse before any C++ is compiled (no Unreal needed).

- Build.cs: the class and its constructor have the name of the file; every project module it lists exists.
- Exactly one IMPLEMENT_MODULE per module, with the name of the module and a module class that exists.
- .uplugin: every module has its folder and the other way round; plugins of the project and of the engine
  that the modules depend on are listed; a listed project plugin exists.
- .uproject: every project plugin it lists exists.
- Header names are unique in the project (UHT names the .gen.cpp after them), `#include "X.generated.h"` has
  the name of its header and is the last include.
- No container in a container, bool bitfield, reference or std type in a UPROPERTY; no container in a
  container, struct pointer, TOptional, TFunction or view in a UFUNCTION; no `= 0` in a reflected class.
- The longest generated path stays under the 260 characters of Windows (root counted as 60 characters).

Usage: python3 Tools/CodeChecks/check_build_setup.py [repo root]
"""
import json, os, re, sys
ROOT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..'))
# Engine modules that live in an engine plugin -> plugin
ENGINE_PLUGINS = {
    'EnhancedInput': 'EnhancedInput', 'GameplayAbilities': 'GameplayAbilities', 'Niagara': 'Niagara',
    'CableComponent': 'CableComponent', 'MotionWarping': 'MotionWarping', 'ContextualAnimation': 'ContextualAnimation',
    'DaySequence': 'DaySequence', 'StateTreeModule': 'StateTree', 'GameplayStateTreeModule': 'GameplayStateTree',
    'CommonUI': 'CommonUI', 'MetasoundEngine': 'Metasound',
}
ROOT_LENGTH = 60  # C:\\Users\\<name>\\Desktop\\Millionnaires\\Millionnaires
PARENS = r'\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)'
# Inside the brackets of the first one: two containers side by side in a parameter list are fine.
NESTED = re.compile(r'\bT(?:Array|Set|Map)<(?:[^;()<>]|<[^<>]*>)*\bT(?:Array|Set|Map)<')
problems = []


def read(path):
    with open(path, 'rb') as f:
        return f.read().decode('utf-8-sig', errors='replace')


def strip(t):
    return re.sub(r'"(?:\\.|[^"\\\n])*"|/\*.*?\*/|//[^\n]*',
                  lambda m: m[0] if m[0][0] == '"' else '\n' * m[0].count('\n'), t, flags=re.S)


def rel(path):
    return os.path.relpath(path, ROOT).replace(os.sep, '/')


files = [os.path.join(d, f) for top in ('Source', 'Plugins') for d, dn, fs in os.walk(os.path.join(ROOT, top))
         if not {'Intermediate', 'Binaries'} & set(d.split(os.sep)) for f in fs]
modules = {os.path.basename(p)[:-9]: p for p in files if p.endswith('.Build.cs')}
plugins = {os.path.basename(p)[:-8]: p for p in files if p.endswith('.uplugin')}
owner = {}  # module -> plugin
for plugin, path in plugins.items():
    for name, build in modules.items():
        if build.startswith(os.path.dirname(path) + os.sep):
            owner[name] = plugin

depends = {}
for name, path in modules.items():
    t = strip(read(path))
    if not re.search(r'class\s+' + name + r'\s*:\s*ModuleRules', t) or not re.search(r'public\s+' + name + r'\s*\(', t):
        problems.append(f'{rel(path)}: the class and its constructor should be named {name}')
    depends[name] = set(re.findall(r'"(\w+)"', ' '.join(re.findall(r'DependencyModuleNames\s*\.\s*Add(?:Range)?\s*\((.*?)\)\s*;', t, re.S))))
    found = []
    folder = os.path.dirname(path) + os.sep
    for f in files:
        if f.endswith('.cpp') and f.startswith(folder):
            found += re.findall(r'IMPLEMENT_(?:PRIMARY_)?(?:GAME_)?MODULE\s*\(\s*(\w+)\s*,\s*(\w+)', read(f))
    if len(found) != 1 or found[0][1] != name:
        problems.append(f'{rel(path)}: needs one IMPLEMENT_MODULE(..., {name}), found {found}')

for plugin, path in plugins.items():
    try:
        data = json.loads(read(path))
    except ValueError as e:
        problems.append(f'{rel(path)}: {e}')
        continue
    declared, own = {m['Name'] for m in data.get('Modules', [])}, {m for m, p in owner.items() if p == plugin}
    if declared != own:
        problems.append(f'{rel(path)}: modules {sorted(declared ^ own)} are only in the .uplugin or only on disk')
    listed = {p['Name'] for p in data.get('Plugins', []) if p.get('Enabled')}
    needed = {owner.get(d) or ENGINE_PLUGINS.get(d) for m in own for d in depends[m]} - {None, plugin}
    for missing in sorted(needed - listed):
        problems.append(f'{rel(path)}: depends on the plugin {missing} without listing it')
    for unknown in sorted(listed - set(plugins) - set(ENGINE_PLUGINS.values())):
        problems.append(f'{rel(path)}: lists the plugin {unknown}, unknown here (engine plugin: add it to ENGINE_PLUGINS)')

seen = {}
for path in files:
    if not path.endswith('.h'):
        continue
    base = os.path.basename(path)
    if base.lower() in seen:
        problems.append(f'{rel(path)}: same file name as {rel(seen[base.lower()])}')
    seen[base.lower()] = path
    t = strip(read(path))
    generated = re.findall(r'#include\s+"([^"]+)\.generated\.h"', t)
    if generated and (generated != [base[:-2]] or '.generated.h' not in re.findall(r'#include[^\n]+', t)[-1]):
        problems.append(f'{rel(path)}: "{base[:-2]}.generated.h" should be there once, as the last include')
    if not generated:
        continue
    for kind, m in [(k, m) for k in ('UPROPERTY', 'UFUNCTION') for m in re.finditer(k + r'\s*' + PARENS + r'\s*([^;{]+)', t)]:
        where, text = f'{rel(path)}:{t[:m.start(1)].count(chr(10)) + 1}', ' '.join(m[1].split())
        if kind == 'UPROPERTY':
            text = text.split('=')[0]
        if NESTED.search(text):
            problems.append(f'{where}: container in a container: {text[:90]}')
        if kind == 'UPROPERTY' and (re.search(r'\bbool\s+\w+\s*:', text) or '&' in text or re.search(r'std::|\bT(?:Variant|Queue|MultiMap|Function)<', text)):
            problems.append(f'{where}: type UHT refuses: {text[:90]}')
        if kind == 'UFUNCTION' and re.search(r'\bF\w+\s*\*|\bT(?:Optional|Function|SharedPtr|ArrayView|ConstArrayView)<|std::|\bFStringView\b', text):
            problems.append(f'{where}: type UHT refuses: {text[:90]}')
    for m in re.finditer(r'\)\s*(?:const\s*)?=\s*0\s*;', t):
        types = re.findall(r'\b(?:class|struct)\s+(?:\w+_API\s+)?(\w+)[^;{]*\{', t[:m.start()])
        if types and types[-1][0] in 'UA':
            problems.append(f'{rel(path)}:{t[:m.start()].count(chr(10)) + 1}: "= 0" in {types[-1]}: use PURE_VIRTUAL, the engine creates a default object')
    if path.startswith(os.path.join(ROOT, 'Plugins')):
        module = next((n for n, b in modules.items() if path.startswith(os.path.dirname(b) + os.sep)), None)
        if module:
            plugin = rel(os.path.dirname(plugins[owner[module]])) if module in owner else ''
            made = f'{plugin}/Intermediate/Build/Win64/x64/UnrealEditor/Development/{module}/{base[:-2]}.gen.cpp.obj.rsp'
            if ROOT_LENGTH + 1 + len(made) > 259:
                problems.append(f'{rel(path)}: generated path of {ROOT_LENGTH + 1 + len(made)} characters, too long for Windows')

for path in [f for f in os.listdir(ROOT) if f.endswith('.uproject')]:
    for p in json.loads(read(os.path.join(ROOT, path))).get('Plugins', []):
        folder = os.path.join(ROOT, 'Plugins', p['Name'])
        if os.path.isdir(folder) and p['Name'] not in plugins:
            problems.append(f'{path}: {p["Name"]} has a folder and no .uplugin')

print('\n'.join(problems) if problems else f'{len(modules)} modules, {len(plugins)} plugins: no problem.')
sys.exit(1 if problems else 0)
