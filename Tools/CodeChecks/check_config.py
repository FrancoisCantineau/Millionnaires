"""Config sections of project classes: every [/Script/Module.Class] section of Config/*.ini must name
a class of that module, and every key in it a UPROPERTY of the class (or of a project parent class).
A wrong key is silently ignored by Unreal: the tuning just never applies.
Run from the repository root: python3 Tools/CodeChecks/check_config.py"""
import re, os, sys, glob

def read(path):
    raw = open(path, 'rb').read()
    try:
        return raw.decode('utf-8-sig')
    except UnicodeDecodeError:
        return raw.decode('latin-1')

mods = {}
for b in glob.glob('Plugins/**/Source/*/*.Build.cs', recursive=True) + glob.glob('Source/*/*.Build.cs'):
    mods[os.path.basename(os.path.dirname(b))] = os.path.dirname(b)

PROP = re.compile(r'UPROPERTY\([^)]*(?:\([^)]*\)[^)]*)*\)\s*(?:[\w:<>,\* ]+?)\s+(\w+)\s*(?:=[^;]*)?;')
props, parents = {}, {}
for mod, d in mods.items():
    for h in glob.glob(d + '/**/*.h', recursive=True):
        t = read(h)
        for cm in re.finditer(r'class\s+(?:\w+_API\s+)?[UA](\w+)\s*(?:final\s*)?:\s*public\s+[UA]?(\w+)[^{;]*\{', t):
            start = cm.end()
            depth, i = 1, start
            while i < len(t) and depth:
                depth += {'{': 1, '}': -1}.get(t[i], 0)
                i += 1
            props[(mod, cm.group(1))] = set(PROP.findall(t[start:i]))
            parents[cm.group(1)] = cm.group(2)

def all_props(cls):
    out = set()
    seen = set()
    while cls and cls not in seen:
        seen.add(cls)
        for (m, c), names in props.items():
            if c == cls:
                out |= names
        cls = parents.get(cls)
    return out

problems = 0
for ini in sorted(glob.glob('Config/*.ini')):
    section = None
    for n, line in enumerate(read(ini).split('\n'), 1):
        line = line.strip()
        m = re.match(r'\[/Script/(\w+)\.(\w+)\]', line)
        if m:
            section = None
            mod, cls = m.groups()
            if mod in mods:
                if (mod, cls) not in props:
                    print(f'{ini}:{n}: section names {mod}.{cls}, no such class in that module')
                    problems += 1
                else:
                    section = cls
            continue
        if line.startswith('['):
            section = None
            continue
        if not section or not line or line.startswith(';'):
            continue
        key = re.match(r'[+\-!.]?(\w+)', line)
        names = all_props(section)
        if key and names and key.group(1) not in names:
            print(f'{ini}:{n}: [{section}] key {key.group(1)} is not one of its properties')
            problems += 1

print(f'{problems} problem(s).')
sys.exit(1 if problems else 0)
