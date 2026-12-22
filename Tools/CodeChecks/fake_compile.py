#!/usr/bin/env python3
"""Type-checks every .cpp of the project with clang against a fake engine (no Unreal needed).

FakeEngine/*.stubs holds hand-written declarations of the Unreal 5.7 API the project uses, split in
headers by '//@file <include path>' lines. A tiny stand-in for UHT writes the .generated.h files
(Super, StaticClass, Execute_ wrappers, _Implementation declarations). clang then only checks syntax
and types: wrong method names or arguments, missing includes, delegate signatures, printf formats,
const errors, incomplete types, shadowed variables (an error with Unreal's default settings).

It is NOT a proof that the project compiles: the stubs can be wrong or incomplete. When an engine
function is reported missing, check it in the Unreal documentation, then add it to the stubs.

Usage: python3 Tools/CodeChecks/fake_compile.py [plugin or module names...]   (needs clang++ 16 or newer)
"""
import json, os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(tempfile.gettempdir(), 'fake_unreal')
SKIP = {'LightAwareness', 'DayNightCycleSystem'}  # third party, or render code the stubs do not cover

STRUCTS = set()  # every USTRUCT of the project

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

def write_engine():
    for fn in os.listdir(os.path.join(HERE, 'FakeEngine')):
        if fn.endswith('.stubs'):
            parts = re.split(r'^//@file (\S+)\s*$', read(os.path.join(HERE, 'FakeEngine', fn)), flags=re.M)
            for path, body in zip(parts[1::2], parts[2::2]):
                write(os.path.join(OUT, 'Engine', path), body)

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
        params = [re.sub(r'UPARAM\([^)]*\)\s*', '', re.sub(r'\s*=[^=].*$', '', p, flags=re.S)) for p in split_params(body[s.end():close - 1])]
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
            text = f'public: typedef {sup} Super; typedef {name} ThisClass; static UClass* StaticClass(); {ctor}' \
                   + ' '.join(b) + f' private: {name}({name}&&); {name}(const {name}&);'
        out.append(f'#define {fid}_{line}_GENERATED_BODY {text}')
        out.append(f'{kind} {name};')
    out[2:2] = [f'class {c};' for c in sorted(forward)] + [f'struct {c};' for c in sorted(structs)]
    return '\n'.join(out) + '\n'

def main():
    mods = find_modules()
    for m in mods.values():
        for d, dn, fs in os.walk(m['dir']):
            for f in fs:
                if f.endswith('.h'):
                    STRUCTS.update(re.findall(r'USTRUCT\s*\([^\n]*\)\s*struct\s+(?:\w+_API\s+)?(\w+)', read(os.path.join(d, f))))
    write_engine()
    def closure(m, seen):
        for d in mods[m]['public']:
            if d in mods and d not in seen:
                seen.add(d); closure(d, seen)
        return seen
    jobs = []
    wanted = set(sys.argv[1:])
    for name, m in mods.items():
        gen = os.path.join(OUT, 'Gen', name)
        for d, dn, fs in os.walk(m['dir']):
            for f in fs:
                if f.endswith('.h') and '.generated.h' in read(os.path.join(d, f)):
                    write(os.path.join(gen, f[:-2] + '.generated.h'), generated(os.path.join(d, f)))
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
        inc += ['-I' + os.path.join(m['dir'], 'Private'), '-I' + m['dir'], '-isystem', os.path.join(OUT, 'Engine')]
        api = [f'-D{v.upper()}_API=' for v in mods]
        for d, dn, fs in os.walk(m['dir']):
            for f in fs:
                if f.endswith('.cpp'):
                    jobs.append((os.path.join(d, f), inc + api))
    base = ['clang++', '-std=c++20', '-fsyntax-only', '-ferror-limit=0', '-Wno-everything', '-Wshadow', '-Wshadow-uncaptured-local', '-Wshadow-field-in-constructor',
             '-fno-caret-diagnostics', '-fms-extensions', '-ftemplate-backtrace-limit=4']
    api = [f'-D{v.upper()}_API=' for v in mods]
    pch = os.path.join(OUT, 'shared.pch')
    r = subprocess.run([f for f in base if f != '-fsyntax-only'] + api + ['-isystem', os.path.join(OUT, 'Engine'), '-x', 'c++-header',
                        os.path.join(OUT, 'Engine', 'FakeSharedPCH.h'), '-o', pch], capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stderr)
    flags = base + ['-include-pch', pch]
    def run(job):
        r = subprocess.run(flags + job[1] + [job[0]], capture_output=True, text=True)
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
    print(f'{len(jobs)} files, {errors} problem(s)')
    sys.exit(1 if errors else 0)

if __name__ == '__main__':
    main()
