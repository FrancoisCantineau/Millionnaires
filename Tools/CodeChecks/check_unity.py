"""Unity build clashes. Unreal glues the .cpp files of a module together (unity build), so two files
of the same module may not define the same name at file scope, even when each one hides it:
anonymous namespaces, `static` functions and variables, UE_DEFINE_GAMEPLAY_TAG_STATIC,
DEFINE_LOG_CATEGORY_STATIC, file-local structs. A `#define LOCTEXT_NAMESPACE` must also be
`#undef`-ed at the end of its file, or the next glued file redefines it.
Builds that disable unity (adaptive non-unity on edited files) hide these errors until a clean build.
Run from the repository root: python3 Tools/CodeChecks/check_unity.py"""
import os, re, sys, glob
from collections import defaultdict

TAG_STATIC = re.compile(r'UE_DEFINE_GAMEPLAY_TAG_STATIC\(\s*(\w+)')
LOG_STATIC = re.compile(r'DEFINE_LOG_CATEGORY_STATIC\(\s*(\w+)')
STATIC_DECL = re.compile(r'^static\s+(?:const\s+|constexpr\s+|inline\s+)*[\w:<>,\*&\s]+?[\s\*&](\w+)\s*(?:\(|=|;|\[|\{)')
NS_ITEM_FUNC = re.compile(r'^\s*(?:static\s+|inline\s+|constexpr\s+|const\s+|FORCEINLINE\s+)*[\w:<>,\*&]+(?:\s*<[^>]*>)?[\s\*&]+(\w+)\s*\(')
NS_ITEM_VAR = re.compile(r'^\s*(?:static\s+)?(?:constexpr|const)\s+[\w:<>,\*&\s]+?[\s\*&](\w+)\s*(?:=|\{|\[)')
NS_ITEM_TYPE = re.compile(r'^\s*(?:struct|class|enum(?:\s+class)?|using)\s+(\w+)')
KEYWORDS = {'if', 'for', 'while', 'switch', 'return', 'sizeof', 'operator', 'else', 'TEXT', 'check', 'ensure'}

def strip_comments(text):
    text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), text, flags=re.S)
    text = re.sub(r'//[^\n]*', '', text)
    text = re.sub(r'"(?:\\.|[^"\\])*"', '""', text)
    return text

def file_scope_names(text):
    names = set()
    names.update('tag:' + n for n in TAG_STATIC.findall(text))
    names.update('log:' + n for n in LOG_STATIC.findall(text))
    lines = text.split('\n')
    depth = 0
    anon_depths = []   # (brace depth, namespace name) of each open namespace body
    pending_anon = None
    for line in lines:
        stripped = line.strip()
        if depth == 0 and stripped.startswith('static ') and '(' in stripped or (depth == 0 and stripped.startswith('static ')):
            m = STATIC_DECL.match(stripped)
            if m and m.group(1) not in KEYWORDS:
                names.add(m.group(1))
        if anon_depths and depth == anon_depths[-1][0]:
            for rx in (NS_ITEM_TYPE, NS_ITEM_VAR, NS_ITEM_FUNC):
                m = rx.match(line)
                if m and m.group(1) not in KEYWORDS:
                    names.add('::'.join(n for _, n in anon_depths if n) + ('::' if any(n for _, n in anon_depths) else '') + m.group(1))
                    break
        ns = re.match(r'^\s*namespace\s*(\w*)\s*(\{|$)', line)
        if ns:
            pending_anon = ns.group(1)
        for ch in line:
            if ch == '{':
                depth += 1
                if pending_anon is not None:
                    anon_depths.append((depth, pending_anon))
                    pending_anon = None
            elif ch == '}':
                if anon_depths and depth == anon_depths[-1][0]:
                    anon_depths.pop()
                depth -= 1
    return names

def module_dirs():
    for build in glob.glob('Plugins/**/Source/*/*.Build.cs', recursive=True) + glob.glob('Source/*/*.Build.cs'):
        yield os.path.dirname(build)

problems = 0
for mod in sorted(module_dirs()):
    owners = defaultdict(list)
    for cpp in glob.glob(os.path.join(mod, '**', '*.cpp'), recursive=True):
        raw = open(cpp, encoding='utf-8-sig', errors='replace').read()
        text = strip_comments(raw)
        for name in file_scope_names(text):
            owners[name].append(cpp)
        defines = re.findall(r'^\s*#define\s+LOCTEXT_NAMESPACE\b', raw, flags=re.M)
        undefs = re.findall(r'^\s*#undef\s+LOCTEXT_NAMESPACE\b', raw, flags=re.M)
        if len(defines) != len(undefs):
            print(f'{cpp}: #define LOCTEXT_NAMESPACE without matching #undef (unity build)')
            problems += 1
    for name, files in sorted(owners.items()):
        if len(files) > 1:
            print(f'{os.path.basename(mod)}: "{name.split(":")[-1]}" defined at file scope in {len(files)} files: ' + ', '.join(os.path.relpath(f, mod) for f in files))
            problems += 1

print(f'{problems} problem(s).')
sys.exit(1 if problems else 0)
