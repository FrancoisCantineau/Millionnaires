#!/usr/bin/env python3
"""Writes the reference part of every project plugin's README.md, from the code.

Each Plugins/<Name>/README.md keeps its hand-written text; the part between
<!-- BEGIN GENERATED --> and <!-- END GENERATED --> is rewritten:
  - what to copy into another project (the plugin and every project plugin it needs),
  - engine plugins to enable,
  - the classes you use (components to add, actors to place, data assets to create,
    subsystems that start by themselves, interfaces to implement, Blueprint libraries),
  - Project Settings pages, game text keys, native gameplay tags, console commands,
  - gameplay event bus tags it listens to by name (soft links to other plugins).

Usage: python3 Tools/PluginDocs/generate_plugin_readmes.py [--check]
--check: exit 1 if a README is missing or out of date (for CI / before a PR).
"""
import json, os, re, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
PLUGINS = os.path.join(ROOT, 'Plugins')
BEGIN, END = '<!-- BEGIN GENERATED -->', '<!-- END GENERATED -->'
THIRD_PARTY = {'LightAwareness'}

def read(p):
    with open(p, 'rb') as f:
        return f.read().decode('utf-8-sig', errors='replace')

def first_sentence(doc):
    doc = re.sub(r'^\s*/\*\*|\*/\s*$', '', doc.strip())
    lines = [re.sub(r'^\s*\*\s?', '', l).strip() for l in doc.splitlines()]
    text = ' '.join(l for l in lines if l and not l.startswith('@'))
    text = re.sub(r'\s+', ' ', text).strip()
    m = re.match(r'(.+?[.!?])(\s|$)', text)
    s = m.group(1) if m else text
    return s if len(s) <= 220 else s[:217].rstrip() + '...'

plugins = {}
for name in sorted(os.listdir(PLUGINS)):
    d = os.path.join(PLUGINS, name)
    ups = [f for f in os.listdir(d) if f.endswith('.uplugin')] if os.path.isdir(d) else []
    if not ups:
        continue
    data = json.loads(read(os.path.join(d, ups[0])))
    pname = ups[0][:-8]
    plugins[pname] = {'dir': d, 'data': data, 'folder': name}

project_plugins = set(plugins)

def closure(p):
    seen, stack = [], [p]
    while stack:
        x = stack.pop()
        if x in seen or x not in plugins:
            continue
        seen.append(x)
        stack.extend(q['Name'] for q in plugins[x]['data'].get('Plugins', []))
    return seen

def engine_plugins(p):
    out = set()
    for x in closure(p):
        out |= {q['Name'] for q in plugins[x]['data'].get('Plugins', []) if q['Name'] not in project_plugins}
    return sorted(out)

CLASS_RE = re.compile(r'(/\*\*(?:(?!\*/).)*\*/\s*)?^\s*UCLASS\s*\(((?:[^()]|\([^()]*\))*)\)\s*class\s+\w+_API\s+(\w+)\s*(?:final\s*)?:\s*public\s+(\w+)', re.S | re.M)
IFACE_RE = re.compile(r'(/\*\*(?:(?!\*/).)*\*/\s*)?^\s*class\s+\w+_API\s+(I\w+)\s*\{?\s*\n?\s*GENERATED_BODY', re.S | re.M)
SETTINGS_BASES = {'UDeveloperSettings', 'UDeveloperSettingsBackedByCVars'}
COMPONENT_HINT = ('Component',)

def scan(p):
    info = {'components': [], 'actors': [], 'assets': [], 'subsystems': [], 'interfaces': [], 'libraries': [],
            'widgets': [], 'settings': [], 'other': [], 'tags': set(), 'texts': set(), 'commands': set(), 'listens': set(),
            'own_tag_roots': set()}
    src = os.path.join(plugins[p]['dir'], 'Source')
    if not os.path.isdir(src):
        return info
    all_text = []
    for d, subs, fs in os.walk(src):
        subs[:] = [sub for sub in subs if sub != 'Tests']   # the tags of the automatic tests are nobody's business
        for fn in fs:
            if not fn.endswith(('.h', '.cpp')):
                continue
            full = os.path.join(d, fn)
            t = read(full)
            all_text.append(t)
            rel = full.replace(os.sep, '/')
            if fn.endswith('.h') and ('/Public/' in rel or '/Classes/' in rel):
                for m in CLASS_RE.finditer(t):
                    doc, spec, cname, base = m.group(1) or '', m.group(2), m.group(3), m.group(4)
                    entry = (cname, base, first_sentence(doc) if doc else '', spec)
                    if 'Abstract' in spec and 'Blueprintable' not in spec and not base.endswith('Settings'):
                        kind = 'other'
                    elif base in SETTINGS_BASES:
                        kind = 'settings'
                    elif 'Subsystem' in base:
                        kind = 'subsystems'
                    elif base in ('UBlueprintFunctionLibrary',):
                        kind = 'libraries'
                    elif 'BlueprintSpawnableComponent' in spec or (base.endswith('Component') and cname.endswith('Component')):
                        kind = 'components'
                    elif base in ('UDataAsset', 'UPrimaryDataAsset') or cname.endswith(('Definition', 'DataAsset', 'Profile', 'Archetype', 'Table', 'Catalog')) and base.startswith('U') and 'Widget' not in base:
                        kind = 'assets'
                    elif base.startswith('A'):
                        kind = 'actors'
                    elif 'Widget' in base:
                        kind = 'widgets'
                    else:
                        kind = 'other'
                    info[kind].append(entry)
                for m in IFACE_RE.finditer(t):
                    info['interfaces'].append((m.group(2), '', first_sentence(m.group(1)) if m.group(1) else '', ''))
            for m in re.finditer(r'UE_DEFINE_GAMEPLAY_TAG(?:_COMMENT|_STATIC)?\s*\(\s*\w+\s*,\s*"([^"]+)"', t):
                info['tags'].add(m.group(1))
            for m in re.finditer(r'GameText::(?:Get|GetAll)\s*\(\s*TEXT\("([^"]+)"\)', t):
                info['texts'].add(m.group(1))
            for m in re.finditer(r'FAutoConsoleCommand(?:WithWorldAndArgs|WithWorld|WithArgs|WithOutputDevice)?\s+\w+\s*\(\s*TEXT\("([^"]+)"\)', t):
                info['commands'].add(m.group(1))
            for m in re.finditer(r'(?:RequestGameplayTag|RuntimeTag)\s*\(\s*(?:FName\()?TEXT\("((?:Event)\.[^"]+)"\)', t):
                info['listens'].add(m.group(1))
            for m in re.finditer(r'TEXT\("(Event\.[A-Za-z0-9_.]+)"\)', t):
                info['listens'].add(m.group(1))
    roots = {'.'.join(t.split('.')[:2]) for t in info['tags']}
    info['listens'] = {t for t in info['listens'] if t not in info['tags'] and '.'.join(t.split('.')[:2]) not in roots}
    for k in ('components', 'actors', 'assets', 'subsystems', 'interfaces', 'libraries', 'widgets', 'settings', 'other'):
        seen, uniq = set(), []
        for e in info[k]:
            if e[0] not in seen:
                seen.add(e[0]); uniq.append(e)
        info[k] = sorted(uniq)
    return info

def table(rows, header):
    if not rows:
        return ''
    out = [f'| {header} | |', '|---|---|']
    for cname, base, doc, _ in rows:
        out.append(f'| `{cname}` | {doc.replace("|", "/")} |')
    return '\n'.join(out) + '\n'

def tier(p):
    cat = plugins[p]['data'].get('Category', '')
    if p in THIRD_PARTY:
        return 'Third party'
    if 'Bridges' in cat:
        return 'Bridge (glue between two plugins: disable it and they stop talking)'
    if 'Contracts' in cat:
        return 'Contract (interfaces only)'
    if p.startswith('Ship') or p in ('CrewRescue',):
        return 'Game layer (Millionnaires-specific, reusable as an example)'
    return 'Reusable'

def generate(p):
    info = scan(p)
    data = plugins[p]['data']
    deps = closure(p)
    copy = [plugins[x]['folder'] for x in deps]
    lines = [BEGIN, '', '## Reference (generated from the code)', '']
    lines.append(f'**Kind:** {tier(p)}  ')
    lines.append(f'**Copy into another project:** ' + ', '.join(f'`Plugins/{c}`' for c in copy) + '  ')
    eng = engine_plugins(p)
    lines.append('**Engine plugins:** ' + (', '.join(eng) if eng else 'none') + '  ')
    lines.append('Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.')
    lines.append('')
    sections = [
        ('components', 'Components to add (in Blueprint, on the actor that needs them)'),
        ('actors', 'Actors to place or subclass'),
        ('assets', 'Data assets to create'),
        ('subsystems', 'Subsystems (start by themselves)'),
        ('interfaces', 'Interfaces to implement'),
        ('widgets', 'Widgets'),
        ('libraries', 'Blueprint function libraries'),
        ('settings', 'Project Settings pages'),
    ]
    for key, title in sections:
        if info[key]:
            lines += [f'### {title}', '', table(info[key], 'Class')]
    if info['texts']:
        lines += ['### Game texts', '',
                  'Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts '
                  '(`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:', '',
                  ', '.join(f'`{k}`' for k in sorted(info['texts'])), '']
    if info['tags']:
        lines += ['### Gameplay tags it defines', '', ', '.join(f'`{k}`' for k in sorted(info['tags'])), '']
    if info['listens']:
        lines += ['### Event bus tags it reacts to or sends by name', '',
                  'Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.', '',
                  ', '.join(f'`{k}`' for k in sorted(info['listens'])), '']
    if info['commands']:
        lines += ['### Console commands', '', ', '.join(f'`{k}`' for k in sorted(info['commands'])), '']
    lines += [END, '']
    return '\n'.join(lines)

def compose(p, existing):
    gen = generate(p)
    if existing and BEGIN in existing and END in existing:
        head = existing[:existing.index(BEGIN)].rstrip() + '\n\n'
        tail = existing[existing.index(END) + len(END):].strip()
        return head + gen + ('\n' + tail + '\n' if tail else '')
    if existing:
        return existing.rstrip() + '\n\n' + gen
    data = plugins[p]['data']
    title = f'# {p}\n\n{data.get("Description", "").strip()}\n\n'
    return title + gen

def main():
    check = '--check' in sys.argv
    stale = []
    for p in plugins:
        if p in THIRD_PARTY:
            continue
        path = os.path.join(plugins[p]['dir'], 'README.md')
        existing = read(path) if os.path.exists(path) else ''
        new = compose(p, existing)
        if new != existing:
            stale.append(p)
            if not check:
                with open(path, 'w', encoding='utf-8', newline='\n') as f:
                    f.write(new)
    if check:
        for p in stale:
            print(f'README out of date: {p} (run Tools/PluginDocs/generate_plugin_readmes.py)')
        sys.exit(1 if stale else 0)
    print(f'{len(stale)} README(s) written.')

if __name__ == '__main__':
    main()
