"""Gameplay tags: every tag named in C++, config or content scripts must be registered somewhere
(native UE_DEFINE_GAMEPLAY_TAG*, Config/DefaultGameplayTags.ini, Config/Tags/*.ini, a plugin's
Config/Tags/*.ini). RequestGameplayTag on a missing tag asserts at runtime (ensure) and returns an
empty tag, which silently breaks bus subscriptions. Also lists tags defined natively in two modules
(harmless, but one of them is the owner: keep it there).
Run from the repository root: python3 Tools/CodeChecks/check_tags.py"""
import os, re, sys, glob
from collections import defaultdict

ROOT = os.getcwd()
NATIVE = re.compile(r'UE_DEFINE_GAMEPLAY_TAG(?:_COMMENT|_STATIC)?\(\s*\w+\s*,\s*"([^"]+)"')
REQUEST = re.compile(r'RequestGameplayTag\(\s*(?:TEXT\(|FName\()?\s*"([^"]+)"')
INI_DEF = re.compile(r'GameplayTagList=\(Tag="([^"]+)"')
INI_USE = re.compile(r'(?<![A-Za-z])TagName="([^"]+)"')
PY_USE = re.compile(r'["\']([A-Z][A-Za-z0-9_]*(?:\.[A-Za-z0-9_]+)+)["\']')

def module_of(path):
    parts = path.split(os.sep)
    if 'Source' in parts:
        i = parts.index('Source')
        if i + 1 < len(parts):
            return parts[i + 1]
    return parts[0]

defined = defaultdict(set)   # tag -> where
native_by_module = defaultdict(set)
uses = []                    # (tag, file, line)
py_uses = []                 # string literals in content scripts that look like tags

for path in glob.glob('Plugins/**/*.*', recursive=True) + glob.glob('Source/**/*.*', recursive=True):
    if not path.endswith(('.h', '.cpp')):
        continue
    text = open(path, encoding='utf-8-sig', errors='replace').read()
    for m in NATIVE.finditer(text):
        defined[m.group(1)].add(path)
        native_by_module[m.group(1)].add(module_of(path))
    for m in REQUEST.finditer(text):
        uses.append((m.group(1), path, text.count('\n', 0, m.start()) + 1))

ini_files = glob.glob('Config/*.ini') + glob.glob('Config/Tags/*.ini') + glob.glob('Plugins/*/Config/**/*.ini', recursive=True)
for path in ini_files:
    for n, line in enumerate(open(path, encoding='utf-8-sig', errors='replace'), 1):
        for m in INI_DEF.finditer(line):
            defined[m.group(1)].add(path)
        for m in INI_USE.finditer(line):
            uses.append((m.group(1), path, n))

for path in glob.glob('Content/Python/**/*.py', recursive=True):
    for n, line in enumerate(open(path, encoding='utf-8-sig', errors='replace'), 1):
        for m in PY_USE.finditer(line):
            before = line[:m.start()].rstrip()
            if before.endswith('+') or before.endswith('startswith('):
                continue  # a prefix being concatenated or matched, not a whole tag
            py_uses.append((m.group(1), path, n))

roots = {t.split('.')[0] for t in defined}
uses += [u for u in py_uses if u[0].split('.')[0] in roots and not u[0].endswith(('.py', '.json', '.ini', '.uasset'))]
parents = set()
for t in defined:
    p = t.split('.')
    for i in range(1, len(p)):
        parents.add('.'.join(p[:i]))

problems = 0
seen = set()
for tag, path, line in sorted(uses, key=lambda u: (u[1], u[2])):
    if tag in defined or tag in parents or (tag, path) in seen:
        continue
    seen.add((tag, path))
    if path.endswith('.py'):
        print(f'{path}:{line}: warning: "{tag}" looks like a tag but is never registered (check it is a suffix or a name)')
        continue
    print(f'{path}:{line}: tag "{tag}" is never registered')
    problems += 1

dups = {t: m for t, m in native_by_module.items() if len(m) > 1}
for t, m in sorted(dups.items()):
    print(f'note: "{t}" defined natively in {len(m)} modules: {", ".join(sorted(m))}')

print(f'{problems} problem(s), {len(defined)} tags registered, {len(uses)} uses checked, {len(dups)} multi-module native tag(s).')
sys.exit(1 if problems else 0)
