#!/usr/bin/env python3
"""Type-checks every .cpp of the project with clang against a fake engine (no Unreal needed).

FakeEngine/*.stubs holds hand-written declarations of the Unreal 5.7 API the project uses, split in
headers by '//@file <include path>' lines. A tiny stand-in for UHT writes the .generated.h files
(Super, StaticClass, Execute_ wrappers, _Implementation declarations). clang then only checks syntax
and types: wrong method names or arguments, missing includes, delegate signatures, printf formats,
const errors, incomplete types, shadowed variables (an error with Unreal's default settings).

Two more passes copy what UnrealBuildTool compiles besides the .cpp files:
- a stand-in .gen.cpp per reflected header: the header alone, the size of every UFUNCTION parameter, the
  default constructor, copy and destructor of every USTRUCT, the destructor of every UCLASS;
- a unity file per module, all its .cpp glued together: names of two files that clash, ambiguous calls
  between two `using namespace`, a macro left defined.

It is NOT a proof that the project compiles: the stubs can be wrong or incomplete. When an engine
function is reported missing, check it in the Unreal documentation, then add it to the stubs.

--link also builds the object files and looks for what the linker would refuse: a function declared but
never defined, or used by another module without being exported (MODULE_API). About a minute more.

Usage: python3 Tools/CodeChecks/fake_compile.py [--link] [plugin or module names...]   (needs clang++ 16 or newer)
"""
import json, os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(tempfile.gettempdir(), 'fake_unreal')
SKIP = {'LightAwareness', 'DayNightCycleSystem'}  # third party, or render code the stubs do not cover

ENGINE_TEXT = ''.join(open(os.path.join(HERE, 'FakeEngine', f), encoding='utf-8').read() for f in sorted(os.listdir(os.path.join(HERE, 'FakeEngine'))))
ENGINE_CLASSES = set(re.findall(r'\b(?:class|struct)\s+(\w+)[^;{()]*\{', ENGINE_TEXT))
ENGINE_STRUCTS = {}  # engine struct -> its header
for _f in sorted(os.listdir(os.path.join(HERE, 'FakeEngine'))):
    _parts = re.split(r'^//@file (\S+)\s*$', open(os.path.join(HERE, 'FakeEngine', _f), encoding='utf-8').read(), flags=re.M)
    for _path, _body in zip(_parts[1::2], _parts[2::2]):
        for _s in re.findall(r'\bstruct\s+(F\w+)[^;{()]*\{', _body):
            ENGINE_STRUCTS.setdefault(_s, _path)
STRUCTS = {}  # every USTRUCT of the project -> its header

def read(p):
    with open(p, 'rb') as f:
        return f.read().decode('utf-8-sig', errors='replace')

def write(p, text):
    if os.path.exists(p) and read(p) == text:
        return
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, 'w', encoding='utf-8') as f:
        f.write(text)

def strip(t):
    """Removes comments, keeps the line numbers."""
    pat = re.compile(r'"(?:\\.|[^"\\\n])*"|/\*.*?\*/|//[^\n]*', re.S)
    return pat.sub(lambda m: m.group(0) if m.group(0)[0] == '"' else '\n' * m.group(0).count('\n'), t)

def with_bodies(t):
    """Gives a body to the function templates of the stubs: clang refuses to leave one undefined when it takes a lambda."""
    out, i = [], 0
    for m in re.finditer(r'\btemplate\s*<|\b(?:begin|end|Add|Emplace|AddDefaulted_GetRef|AddDefaulted|Last|Num|IsEmpty|operator\[\]|TArray|~TArray|Push|Pop|Reset|Empty|Reserve|RemoveAt|Append|Insert|IsValidIndex|Swap)\s*\(', t):
        if m.start() < i:
            continue
        j, depth = m.start(), 0
        while j < len(t) and not (t[j] == ';' and depth == 0):
            if t[j] == '{' and depth == 0 and not re.search(r'\brequires\s*(\([^{}]*\))?\s*$', t[max(0, j - 200):j]):
                break
            if t[j] == '}' and depth == 0:
                break
            depth += (t[j] in '({') - (t[j] in ')}')
            j += 1
        text = t[m.start():j]
        if j < len(t) and t[j] == ';' and '(' in text and not re.search(r'=\s*(default|delete|0)\s*$|\bfriend\b|\bconcept\b|\busing\b|\bconstexpr\b|\b(class|struct)\s+\w+\s*$', text) \
                and '#define' not in t[t.rfind('\n', 0, m.start()) + 1:m.start()]:
            out += [t[i:j], ' { __builtin_trap(); }']
            i = j + 1
    return ''.join(out) + t[i:]

def write_engine(bodies=False):
    for fn in os.listdir(os.path.join(HERE, 'FakeEngine')):
        if fn.endswith('.stubs'):
            parts = re.split(r'^//@file (\S+)\s*$', read(os.path.join(HERE, 'FakeEngine', fn)), flags=re.M)
            for path, body in zip(parts[1::2], parts[2::2]):
                write(os.path.join(OUT, 'EngineLink' if bodies else 'Engine', path), with_bodies(body) if bodies else body)

def find_modules():
    mods = {}
    for base in ('Plugins', 'Source'):
        for d, dn, fs in os.walk(os.path.join(ROOT, base)):
            for f in fs:
                if f.endswith('.Build.cs'):
                    t = re.sub(r'//[^\n]*', '', read(os.path.join(d, f)))
                    def deps(kind):
                        return {s for b in re.findall(kind + r'DependencyModuleNames\s*\.\s*Add(?:Range)?\s*\((.*?)\)\s*;', t, re.S)
                                for s in re.findall(r'"([^"]+)"', b)}
                    mods[f[:-9]] = {'dir': d, 'public': deps('Public'), 'private': deps('Private')}
    return mods

def split_params(s):
    out, depth, cur = [], 0, ''
    for ch in s:
        depth += {'(': 1, '<': 1, '[': 1, '{': 1, ')': -1, '>': -1, ']': -1, '}': -1}.get(ch, 0)
        if ch == ',' and depth == 0:
            out.append(cur); cur = ''
        else:
            cur += ch
    return [p.strip() for p in out + [cur] if p.strip()]

def balanced(t, i, a='(', b=')'):
    depth = 0
    while i < len(t):
        depth += (t[i] == a) - (t[i] == b)
        i += 1
        if depth == 0:
            return i
    return len(t)

FUNC = re.compile(r'UFUNCTION\s*\(')
SIG = re.compile(r'\s*(?:virtual\s+)?([\w:<>,\*&\s]+?[\s\*&>])(\w+)\s*\(')

def functions(body):
    for m in FUNC.finditer(body):
        end = balanced(body, m.end() - 1)
        s = SIG.match(body, end)
        if not s:
            continue
        close = balanced(body, s.end() - 1)
        tail = re.match(r'\s*(const)?', body[close:]).group(1) or ''
        params = [re.sub(r'\s*=[^=].*$', '', re.sub(r'UPARAM\((?:[^()]|\([^()]*\))*\)\s*', '', p), flags=re.S) for p in split_params(body[s.end():close - 1])]
        yield body[m.end():end - 1], s.group(1).replace('static ', '').strip(), s.group(2), params, tail

def generated(header):
    t = strip(read(header))
    fid = 'FID_' + re.sub(r'\W', '_', os.path.relpath(header, ROOT))
    out = ['#pragma once', '#include "UObject/Object.h"', '#undef CURRENT_FILE_ID', f'#define CURRENT_FILE_ID {fid}']
    forward, structs = set(), set()  # UHT declares the types its functions use
    for m in re.finditer(r'\bUENUM\s*\(', t):
        end = balanced(t, m.end() - 1)
        e = re.match(r'\s*enum\s+class\s+(\w+)\s*:\s*(\w+)', t[end:])
        if e:
            out.append(f'enum class {e.group(1)} : {e.group(2)}; constexpr bool FakeIsUEnum({e.group(1)}) {{ return true; }}')
    for m in re.finditer(r'\b(class|struct)\s+(?:\w+_API\s+)?(\w+)\s*(?:final\s*)?(?::\s*(?:public\s+)?([\w:]+)[^{;]*)?\{', t):
        kind, name, sup = m.groups()
        end = balanced(t, m.end() - 1, '{', '}')
        body = t[m.end():end]
        g = re.match(r'\s*(?:(?:public|private|protected)\s*:\s*)?GENERATED_(?:UCLASS_|USTRUCT_)?BODY\s*\(\s*\)', body)
        if not g:
            continue
        line = t[:m.end() + g.end()].count('\n') + 1
        b = []
        interface = kind == 'class' and name[0] == 'I' and not sup
        for spec, ret, fn, params, const in functions(body):
            native, impl = 'BlueprintNativeEvent' in spec, 'BlueprintImplementableEvent' in spec
            rpc = re.search(r'\b(Server|Client|NetMulticast)\b', spec)
            args = ', '.join(params)
            forward.update(re.findall(r'\b([UA][A-Z]\w+)\s*\*', ret + ' ' + args))
            structs.update(w for w in re.findall(r'\bF[A-Z]\w+', ret + ' ' + args) if w in STRUCTS)
            if (native or rpc) and not re.search(r'\b' + fn + r'_Implementation\s*\(', body):
                b.append(f'virtual {ret} {fn}_Implementation({args}) {const};')
            if interface and (native or impl):
                b.append(f'static {ret} Execute_{fn}({const} UObject* O{", " if args else ""}{args});')
        if kind == 'struct':
            text = f'static UScriptStruct* StaticStruct(); ' + (f'typedef {sup} Super; ' if sup else '')
        elif interface:
            text = f'public: typedef U{name[1:]} UClassType; typedef {name} ThisClass; virtual UObject* _getUObject() const {{ return nullptr; }} ' \
                   + f'virtual ~{name}() {{}} ' + ' '.join(b) + ' private:'
        else:
            ctor = '' if re.search(r'(?<![~\w])' + name + r'\s*\(', body[g.end():]) else f'{name}(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()); '
            dtor = '' if re.search(r'~' + name + r'\s*\(', body) else f'virtual ~{name}(); '
            text = f'public: typedef {sup} Super; typedef {name} ThisClass; static UClass* StaticClass(); {ctor}{dtor}{name}(struct FVTableHelper& Helper); ' \
                   + ' '.join(b) + f' private: {name}({name}&&); {name}(const {name}&);'
        out.append(f'#define {fid}_{line}_GENERATED_BODY {text}')
        out.append(f'{kind} {name};')
    out[2:2] = [f'class {c};' for c in sorted(forward)] + [f'struct {c};' for c in sorted(structs)]
    return '\n'.join(out) + '\n'

def generated_cpp(header, include):
    """The .gen.cpp of UHT: compiles the header alone, and needs what the header only forward declares."""
    t = strip(read(header))
    out, n = [f'#include "{include}"'], 0
    for m in re.finditer(r'\b(class|struct)\s+(?:\w+_API\s+)?(\w+)\s*(?:final\s*)?(?::\s*(?:public\s+)?([\w:]+)[^{;]*)?\{', t):
        kind, name, sup = m.groups()
        body = t[m.end():balanced(t, m.end() - 1, '{', '}')]
        if not re.match(r'\s*(?:(?:public|private|protected)\s*:\s*)?GENERATED_(?:UCLASS_|USTRUCT_)?BODY\s*\(\s*\)', body):
            continue
        out.append(f'static_assert(sizeof({name}) > 0);')
        if kind == 'struct':
            # UScriptStruct::TCppStructOps: built, destroyed and copied by the engine.
            out.append(f'void FakeOps_{name}(void* P, {name}& A, const {name}& B) {{ new (P) {name}(); A = B; (({name}*)P)->~{name}(); }}')
        elif sup:
            init = '' if re.search(r'(?<![~\w])' + sup + r'\s*\(\s*\)', ENGINE_TEXT) or not re.search(r'(?<![~\w])' + sup + r'\s*\(\s*const FObjectInitializer', ENGINE_TEXT) and sup in ENGINE_CLASSES else ' : Super(Helper)'
            if not re.search(r'~' + name + r'\s*\(', body):
                out.append(f'{name}::~{name}() {{}}')
            out.append(f'{name}::{name}(FVTableHelper& Helper){init} {{}}')
        for spec, ret, fn, params, const in functions(body):
            n += 1
            values = []
            for i, p in enumerate(params):
                q = re.match(r'(.*?)(\w+)\s*$', p, re.S)
                if q:
                    values.append(re.sub(r'^\s*const\s+(?=[^*]*$)|&', '', q.group(1)).strip() + f' P{i};')
            if ret != 'void':
                values.append(re.sub(r'^\s*const\s+(?=[^*]*$)|&|\bvirtual\b|\b\w+_API\b', '', ret).strip() + ' ReturnValue;')
            parms = f'FFakeParms{n}_{name}_{fn}'
            out.append(f'struct {parms} {{ {" ".join(values)} }}; static_assert(sizeof({parms}) > 0);')
    # UHT includes the headers of the structs its functions use, even when the header only forward declares them.
    for s in sorted({w for m in functions(t) for w in re.findall(r'\bF[A-Z]\w+', m[1] + ' ' + ' '.join(m[3]))}):
        where = STRUCTS.get(s) or ENGINE_STRUCTS.get(s)
        if where and not where.startswith('Fake'):
            out.insert(1, f'#include "{where}"')
    return '\n'.join(out) + '\n'

GENERATED = set()  # Class::Function written by UHT: never defined by hand
EXPORTED = set()   # reflected classes another module may name with StaticClass()

def note_generated(header):
    t = strip(read(header))
    for m in re.finditer(r'\b(?:class|struct)\s+(\w+_API\s+)?(\w+)\s*(?:final\s*)?(?::[^{;]*)?\{', t):
        body = t[m.end():balanced(t, m.end() - 1, '{', '}')]
        if m.group(1) or re.search(r'(?:UCLASS|UINTERFACE)\s*\([^{;]*\bMinimalAPI\b[^{;]*$', t[:m.start()]):
            EXPORTED.add(m.group(2))
        for spec, ret, fn, params, const in functions(body):
            if re.search(r'BlueprintNativeEvent|BlueprintImplementableEvent|\b(Server|Client|NetMulticast)\b', spec):
                GENERATED.add(f'{m.group(2)}::{fn}')
                if m.group(2)[0] == 'I':
                    GENERATED.add(f'{m.group(2)}::{fn}_Implementation')

def link(objects, own_types):
    """objects: {module: [.o files]}. Returns the problems a linker would report."""
    defined, used = {}, {}
    def scan(item):
        module, path = item
        out = subprocess.run(['readelf', '-Ws', path], capture_output=True, text=True).stdout
        return module, path, [l.split() for l in out.split('\n')]
    with ThreadPoolExecutor(os.cpu_count()) as ex:
        for module, path, rows in ex.map(scan, [(m, o) for m, l in objects.items() for o in l]):
            for c in rows:
                if len(c) < 8 or c[4] not in ('GLOBAL', 'WEAK') or c[7] == 'Name':
                    continue
                if c[6] == 'UND':
                    used.setdefault(c[7], set()).add((module, path))
                elif c[4] == 'GLOBAL':  # weak = inline or template: every module has its own
                    defined.setdefault(c[7], {})[module] = c[5]
                else:
                    defined.setdefault(c[7], {}).setdefault('*', 'DEFAULT')
    names = sorted(used)
    plain = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')
    problems = []
    for symbol, name in zip(names, plain):
        if name.startswith(('vtable for', 'typeinfo', 'VTT', 'non-virtual thunk', 'guard')):
            continue
        if '::FArguments::' in name or re.match(r'T[A-Z]\w*<', re.sub(r'^[^(]*? (?=T[A-Z]\w*<)', '', name)):
            continue  # Slate arguments and engine templates: declared by the stubs only
        head = re.sub(r'\(.*', '', name).split(' ')[-1]
        owner, _, function = head.rpartition('::')
        where = defined.get(symbol, {})
        users = sorted({m for m, _ in used[symbol]})
        first = os.path.basename(sorted(p for _, p in used[symbol])[0])
        if function in ('StaticClass', 'StaticStruct'):
            home = own_types.get(owner)
            if home and function == 'StaticClass' and owner not in EXPORTED and set(users) - {home}:
                problems.append(f'{name}: {owner} is not exported by {home}, used by {", ".join(set(users) - {home})}')
            continue
        if not where:
            if (owner.split('::')[0] in own_types or any(symbol_owner in own_types for symbol_owner in owner.split('::'))) \
                    and '(FObjectInitializer const&)' not in name and head not in GENERATED and not function.startswith('Execute_'):
                problems.append(f'{name}: declared, never defined (used in {first})')
            elif not owner and function in own_types:
                problems.append(f'{name}: declared, never defined (used in {first})')
            continue
        for module in users:
            if module not in where and '*' not in where and 'DEFAULT' not in where.values():
                problems.append(f'{name}: defined in {", ".join(where)} without {next(iter(where)).upper()}_API, used by {module} ({first})')
    return problems

def main():
    mods = find_modules()
    for m in mods.values():
        for d, dn, fs in os.walk(m['dir']):
            for f in fs:
                if f.endswith('.h'):
                    STRUCTS.update((s, os.path.relpath(os.path.join(d, f), os.path.join(m['dir'], 'Public')).replace(os.sep, '/')) for s in re.findall(r'USTRUCT\s*\([^\n]*\)\s*struct\s+(?:\w+_API\s+)?(\w+)', read(os.path.join(d, f))))
    linking = '--link' in sys.argv
    engine = os.path.join(OUT, 'EngineLink' if linking else 'Engine')
    write_engine(linking)
    def closure(m, seen):
        for d in mods[m]['public']:
            if d in mods and d not in seen:
                seen.add(d); closure(d, seen)
        return seen
    jobs = []
    wanted = set(sys.argv[1:]) - {'--link'}
    for name, m in mods.items():
        gen = os.path.join(OUT, 'Gen', name)
        for d, dn, fs in os.walk(m['dir']):
            for f in fs:
                if f.endswith('.h') and '.generated.h' in read(os.path.join(d, f)):
                    write(os.path.join(gen, f[:-2] + '.generated.h'), generated(os.path.join(d, f)))
                    write(os.path.join(OUT, 'GenCpp', name, f[:-2] + '.gen.cpp'), generated_cpp(os.path.join(d, f), os.path.join(d, f)))
                    m.setdefault('gen', []).append(os.path.join(OUT, 'GenCpp', name, f[:-2] + '.gen.cpp'))
    for name, m in sorted(mods.items()):
        if name in SKIP or (wanted and name not in wanted):
            continue
        visible = {name} | closure(name, set())
        for d in m['private']:
            if d in mods:
                visible |= {d} | closure(d, set())
        inc = []
        for v in visible:
            inc += ['-I' + os.path.join(mods[v]['dir'], 'Public'), '-isystem', os.path.join(OUT, 'Gen', v)]
        inc += ['-I' + os.path.join(m['dir'], 'Private'), '-I' + m['dir'], '-isystem', engine]
        for d, dn, fs in os.walk(m['dir']):
            for f in fs:
                if f.endswith('.cpp'):
                    jobs.append((os.path.join(d, f), inc, name))
        jobs += [(g, inc, name) for g in m.get('gen', [])]
        if not linking:  # every symbol would be defined twice
            for part, files in (('.gen.cpp', m.get('gen', [])), ('.cpp', [j[0] for j in jobs if j[2] == name and not j[0].endswith('.gen.cpp')])):
                files = sorted(files, key=lambda p: os.path.basename(p).lower())
                unity = os.path.join(OUT, 'Unity', name, f'Module.{name}{part}')
                write(unity, ''.join(f'#include "{p}"\n' for p in files))
                jobs.append((unity, inc, name))
    base = ['clang++', '-std=c++20', '-fsyntax-only', '-ferror-limit=0', '-Wno-everything', '-Wshadow', '-Wshadow-uncaptured-local', '-Wshadow-field-in-constructor',
             # Unreal stops on these too: a path without return, a variable read before it is set, delete on a class only declared.
             '-Wreturn-type', '-Wuninitialized', '-Wsometimes-uninitialized', '-Wdelete-incomplete',
             '-fno-caret-diagnostics', '-fms-extensions', '-ftemplate-backtrace-limit=4']
    if linking:
        base[base.index('-fsyntax-only')] = '-c'
        base += ['-fvisibility=hidden', '-fvisibility-inlines-hidden']
    api = [f'-D{v.upper()}_API=' + ('__attribute__((visibility("default")))' if linking else '') for v in mods]
    pch = os.path.join(OUT, 'link.pch' if linking else 'shared.pch')
    r = subprocess.run([f for f in base if f not in ('-fsyntax-only', '-c')] + api + ['-isystem', engine, '-x', 'c++-header',
                        os.path.join(engine, 'FakeSharedPCH.h'), '-o', pch], capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stderr)
    flags = base + ['-include-pch', pch]
    flags += api
    def output(job):
        return os.path.join(OUT, 'Obj', job[2], os.path.relpath(job[0], ROOT).replace(os.sep, '+') + '.o')
    def run(job):
        if linking:
            os.makedirs(os.path.dirname(output(job)), exist_ok=True)
        r = subprocess.run(flags + job[1] + [job[0]] + (['-o', output(job)] if linking else []), capture_output=True, text=True)
        return r.stderr
    seen, errors = set(), 0
    with ThreadPoolExecutor(os.cpu_count()) as ex:
        for text in ex.map(run, jobs):
            keep = False
            for l in text.replace(ROOT + '/', '').split('\n'):
                if re.search(r': (fatal error|error|warning): ', l):
                    keep = l not in seen and 'is used but not defined in this' not in l  # precompiled header side effect
                    errors += keep
                    seen.add(l)
                if keep and l.strip() and not re.match(r'\d+ (error|warning)', l) and 'candidate' not in l:
                    print(l)
    if linking and not errors:
        types, objects = {}, {}
        for name, m in mods.items():
            for d, dn, fs in os.walk(m['dir']):
                for f in fs:
                    if f.endswith('.h'):
                        note_generated(os.path.join(d, f))
                        for t in re.findall(r'^\s*(?:class|struct|namespace)\s+(?:\w+_API\s+)?(\w+)[^;]*?\{', strip(read(os.path.join(d, f))), re.M):
                            types[t] = name
        for job in jobs:
            objects.setdefault(job[2], []).append(output(job))
        for problem in link(objects, types):
            errors += 1
            print(problem)
    print(f'{len(jobs)} files (.gen.cpp and unity files included), {errors} problem(s)')
    sys.exit(1 if errors else 0)

if __name__ == '__main__':
    main()
