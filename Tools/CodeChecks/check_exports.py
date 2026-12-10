#!/usr/bin/env python3
"""Finds classes and structs of public headers that other modules use without being exported.

A UCLASS / USTRUCT / plain class declared in a module's Public/ folder without MODULE_API (or
MinimalAPI) links only inside its module: another module calling its functions or deriving from it
fails at link time ("unresolved external symbol"). This lists such types that are named in another
module's sources. Some hits are harmless (only a pointer or a UPROPERTY of that type), check them.

Usage: python3 Tools/CodeChecks/check_exports.py [repo root]
"""
import os, re, sys

ROOT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..'))

def read(path):
    with open(path, 'rb') as f:
        return f.read().decode('utf-8-sig', errors='replace')

modules = {}
for base in (os.path.join(ROOT, 'Plugins'), os.path.join(ROOT, 'Source')):
    for dirpath, dirnames, filenames in os.walk(base):
        dirnames[:] = [d for d in dirnames if d not in ('Binaries', 'Intermediate', 'Content')]
        for fn in filenames:
            if fn.endswith('.Build.cs'):
                modules[fn[:-9]] = dirpath

decl = re.compile(r'^\s*(?:class|struct)\s+(?!.*\b\w+_API\b)(?:alignas\(\d+\)\s+)?([AUFIE][A-Z]\w+)\s*(?::|\{|final|$)', re.M)
macro_before = re.compile(r'(UCLASS|USTRUCT|UINTERFACE)\s*\(([^)]*)\)\s*$')

types = {}  # type -> module
for name, d in modules.items():
    pub = os.path.join(d, 'Public')
    if not os.path.isdir(pub):
        continue
    for dirpath, _, filenames in os.walk(pub):
        for fn in filenames:
            if not fn.endswith('.h'):
                continue
            text = read(os.path.join(dirpath, fn))
            lines = text.split('\n')
            for i, line in enumerate(lines):
                m = decl.match(line)
                if not m or line.rstrip().endswith(';'):
                    continue
                prev = '\n'.join(lines[max(0, i - 3):i])
                if 'MinimalAPI' in prev:
                    continue
                # USTRUCTs with only data are fine across modules unless functions are called;
                # still listed, the user decides.
                types[m.group(1)] = name

problems = []
for name, d in modules.items():
    for dirpath, _, filenames in os.walk(d):
        for fn in filenames:
            if not fn.endswith(('.h', '.cpp')):
                continue
            text = read(os.path.join(dirpath, fn))
            for t, owner in types.items():
                if owner != name and re.search(r'\b' + re.escape(t) + r'\b', text):
                    problems.append(f'{t} (module {owner}, not exported) used in {name}: {os.path.relpath(os.path.join(dirpath, fn), ROOT)}')

for line in sorted(set(problems)):
    print(line)
print(f'{len(set(problems))} use(s) of non-exported types across modules.')
