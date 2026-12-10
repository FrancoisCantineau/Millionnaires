"""Dynamic delegate bindings: AddDynamic / AddUniqueDynamic / BindDynamic / RemoveDynamic must name a
handler whose parameters match the delegate's declaration exactly (types, const, references), and
the handler must be a UFUNCTION. A mismatch only shows at compile time (static_assert / UHT).
Heuristic: matches members by name across the whole project, so a name shared by two delegates of
different signatures is skipped. Run from the repository root: python3 Tools/CodeChecks/check_delegates.py"""
import re, sys, glob
from collections import defaultdict

DECL = re.compile(r'DECLARE_DYNAMIC_(?:MULTICAST_)?(?:SPARSE_)?DELEGATE(?:_RetVal)?(?:_(\w+?))?\(\s*([^;]*?)\)\s*;?\s*$', re.M)
MEMBER = re.compile(r'^\s*(F\w+)\s+(\w+)\s*;', re.M)
BIND = re.compile(r'(\w+)\s*(?:\.|->)\s*(AddDynamic|AddUniqueDynamic|RemoveDynamic|BindDynamic)\(\s*\w+\s*,\s*&(\w+)::(\w+)\s*\)')
COUNTS = {'': 0, 'OneParam': 1, 'TwoParams': 2, 'ThreeParams': 3, 'FourParams': 4, 'FiveParams': 5,
          'SixParams': 6, 'SevenParams': 7, 'EightParams': 8, 'NineParams': 9}

def norm(t):
    t = re.sub(r'\s+', ' ', t.strip())
    t = re.sub(r'\s*([&*<>,])\s*', r'\1', t)
    return t

def split_args(s):
    out, depth, cur = [], 0, ''
    for ch in s:
        if ch in '<(':
            depth += 1
        elif ch in '>)':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur)
            cur = ''
        else:
            cur += ch
    if cur.strip():
        out.append(cur)
    return [c.strip() for c in out]

files = glob.glob('Plugins/**/*.h', recursive=True) + glob.glob('Source/**/*.h', recursive=True)
texts = {f: open(f, encoding='utf-8-sig', errors='replace').read() for f in files}

delegates = {}   # delegate type -> [param types]
for f, t in texts.items():
    for m in re.finditer(r'DECLARE_DYNAMIC_(MULTICAST_)?DELEGATE(?:_(\w+?))?\(([^;]*?)\)\s*;', t, re.S):
        suffix = m.group(2) or ''
        args = split_args(m.group(3))
        if suffix not in COUNTS or not args:
            continue
        n = COUNTS[suffix]
        name = args[0]
        params = [norm(args[1 + 2 * i]) for i in range(n)] if len(args) >= 1 + 2 * n else None
        if params is not None:
            delegates[name] = params

members = defaultdict(set)  # member name -> delegate types
for f, t in texts.items():
    for m in MEMBER.finditer(t):
        if m.group(1) in delegates:
            members[m.group(2)].add(m.group(1))

# Handler declarations: class -> name -> (param types, is UFUNCTION)
handlers = defaultdict(dict)
for f, t in texts.items():
    for cm in re.finditer(r'class\s+(?:\w+_API\s+)?(\w+)\s*(?:final\s*)?:[^{;]*\{', t):
        cls = cm.group(1)
        start = cm.end()
        depth, i = 1, start
        while i < len(t) and depth:
            depth += {'{': 1, '}': -1}.get(t[i], 0)
            i += 1
        body = t[start:i]
        for fm in re.finditer(r'(UFUNCTION\([^)]*\)\s*)?(?:virtual\s+)?void\s+(\w+)\s*\(([^)]*)\)', body):
            params = []
            for a in split_args(fm.group(3)):
                a = re.sub(r'=.*$', '', a).strip()
                a = re.sub(r'\s+\w+$', '', a) if re.search(r'[\w>&*]\s+\w+$', a) else a
                params.append(norm(a))
            handlers[cls][fm.group(2)] = (params, bool(fm.group(1)))

problems = 0
for f in glob.glob('Plugins/**/*.cpp', recursive=True) + glob.glob('Source/**/*.cpp', recursive=True):
    t = open(f, encoding='utf-8-sig', errors='replace').read()
    for m in BIND.finditer(t):
        member, _, cls, func = m.groups()
        types = members.get(member)
        if not types or len(types) != 1 or func not in handlers.get(cls, {}):
            continue
        expected = delegates[next(iter(types))]
        params, is_ufunction = handlers[cls][func]
        line = t.count('\n', 0, m.start()) + 1
        if not is_ufunction:
            print(f'{f}:{line}: {cls}::{func} is bound to {member} but is not a UFUNCTION')
            problems += 1
        elif params != expected:
            print(f'{f}:{line}: {cls}::{func}({", ".join(params)}) does not match {next(iter(types))}({", ".join(expected)})')
            problems += 1

print(f'{problems} problem(s), {len(delegates)} delegate types.')
sys.exit(1 if problems else 0)
