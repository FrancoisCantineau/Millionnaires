#!/usr/bin/env python3
"""Static checks for the project's C++ modules, for when Unreal cannot be compiled (cloud).

1. Includes vs dependencies: every #include of a header owned by another project module must
   come from a module listed in Build.cs (directly, or through a public dependency of one).
   A PUBLIC header that includes another module's header needs that module in
   PublicDependencyModuleNames.
2. Module vs uplugin: a plugin whose module depends on another project plugin's module should
   list that plugin in its .uplugin "Plugins" (UBT warns otherwise).
3. Plugins listed in the .uproject: every project plugin should be enabled there.

Usage: python3 Tools/CodeChecks/check_includes.py [repo root]
Exit code 1 if something is reported.
"""
import json, os, re, sys

ROOT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..'))

def read(path):
    with open(path, 'rb') as f:
        return f.read().decode('utf-8-sig', errors='replace')

def strip_cs_comments(text):
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    return re.sub(r'//[^\n]*', '', text)

modules = {}   # name -> dict(dir, plugin, public=set, private=set)
plugins = {}   # plugin name -> dict(dir, deps=set, modules=[])

for base in (os.path.join(ROOT, 'Plugins'), os.path.join(ROOT, 'Source')):
    for dirpath, dirnames, filenames in os.walk(base):
        dirnames[:] = [d for d in dirnames if d not in ('Binaries', 'Intermediate', 'Content', 'Resources')]
        for fn in filenames:
            if fn.endswith('.uplugin'):
                data = json.loads(read(os.path.join(dirpath, fn)))
                plugins[fn[:-8]] = {'dir': dirpath, 'deps': {p['Name'] for p in data.get('Plugins', [])},
                                    'modules': [m['Name'] for m in data.get('Modules', [])],
                                    'default': data.get('EnabledByDefault', False) or data.get('Installed', False)}
            if fn.endswith('.Build.cs'):
                name = fn[:-9]
                text = strip_cs_comments(read(os.path.join(dirpath, fn)))
                def deps(kind):
                    out = set()
                    for m in re.finditer(kind + r'\s*\.\s*AddRange\s*\(\s*new\s+string\s*\[\s*\]\s*\{(.*?)\}', text, re.S):
                        out |= set(re.findall(r'"([^"]+)"', m.group(1)))
                    for m in re.finditer(kind + r'\s*\.\s*Add\s*\(\s*"([^"]+)"', text):
                        out.add(m.group(1))
                    return out
                modules[name] = {'dir': dirpath, 'public': deps('PublicDependencyModuleNames'),
                                 'private': deps('PrivateDependencyModuleNames'), 'plugin': None}

for pname, p in plugins.items():
    for m in p['modules']:
        if m in modules:
            modules[m]['plugin'] = pname

# header path (relative to Public/ or Private/ or Classes/, or module root) -> owning module
headers = {}
for name, m in modules.items():
    for dirpath, _, filenames in os.walk(m['dir']):
        for fn in filenames:
            if fn.endswith('.h'):
                full = os.path.join(dirpath, fn)
                rel = os.path.relpath(full, m['dir']).replace(os.sep, '/')
                public = rel.startswith('Public/') or rel.startswith('Classes/')
                for prefix in ('Public/', 'Private/', 'Classes/'):
                    if rel.startswith(prefix):
                        rel = rel[len(prefix):]
                headers.setdefault(rel, []).append((name, public))

def visible(name):
    """Modules whose public headers `name` can include: its deps plus their public deps, transitively."""
    seen = set()
    stack = list(modules[name]['public'] | modules[name]['private'])
    while stack:
        dep = stack.pop()
        if dep in seen:
            continue
        seen.add(dep)
        if dep in modules:
            stack.extend(modules[dep]['public'])
    return seen

def public_visible(name):
    seen = set()
    stack = list(modules[name]['public'])
    while stack:
        dep = stack.pop()
        if dep in seen:
            continue
        seen.add(dep)
        if dep in modules:
            stack.extend(modules[dep]['public'])
    return seen

problems = []
inc_re = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)
for name, m in modules.items():
    vis = visible(name)
    pvis = public_visible(name)
    for dirpath, _, filenames in os.walk(m['dir']):
        for fn in filenames:
            if not fn.endswith(('.h', '.cpp')):
                continue
            full = os.path.join(dirpath, fn)
            rel_in_module = os.path.relpath(full, m['dir']).replace(os.sep, '/')
            in_public = rel_in_module.startswith(('Public/', 'Classes/'))
            text = re.sub(r'/\*.*?\*/', '', read(full), flags=re.S)
            for inc in inc_re.findall(text):
                if inc.endswith('.generated.h'):
                    continue
                owners = headers.get(inc)
                if not owners or any(o == name for o, _ in owners):
                    continue
                ok = False
                for owner, is_public in owners:
                    if not is_public:
                        continue
                    if (owner in pvis) if in_public else (owner in vis):
                        ok = True
                if not ok:
                    own = ', '.join(o for o, _ in owners)
                    where = 'public header' if in_public else 'file'
                    need = 'PublicDependencyModuleNames' if in_public else 'dependencies'
                    if not any(p for _, p in owners):
                        problems.append(f'{name}: {where} {rel_in_module} includes "{inc}" which is PRIVATE in {own}')
                    else:
                        problems.append(f'{name}: {where} {rel_in_module} includes "{inc}" from {own}, missing in {need}')

    plugin = m['plugin']
    if plugin:
        for dep in m['public'] | m['private']:
            dep_plugin = modules.get(dep, {}).get('plugin') if dep in modules else None
            if dep_plugin and dep_plugin != plugin and dep_plugin not in plugins[plugin]['deps']:
                problems.append(f'{plugin}.uplugin: module {name} depends on {dep} but "Plugins" does not list {dep_plugin}')

uproject = [f for f in os.listdir(ROOT) if f.endswith('.uproject')]
if uproject:
    data = json.loads(read(os.path.join(ROOT, uproject[0])))
    listed = {p['Name'] for p in data.get('Plugins', []) if p.get('Enabled', False)}
    for pname, p in plugins.items():
        if os.path.relpath(p['dir'], ROOT).startswith('Plugins') and pname not in listed and not p['default']:
            problems.append(f'{uproject[0]}: project plugin {pname} is not enabled')

for line in sorted(set(problems)):
    print(line)
print(f'{len(set(problems))} problem(s), {len(modules)} modules, {len(plugins)} plugins checked.')
sys.exit(1 if problems else 0)
