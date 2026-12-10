#!/usr/bin/env python3
"""Reflection (UHT) and API checks that do not need Unreal.

- A header declaring UCLASS/USTRUCT/UENUM/UINTERFACE includes "<File>.generated.h", as its LAST include.
- Reflected classes and structs have GENERATED_BODY / GENERATED_UCLASS_BODY / GENERATED_USTRUCT_BODY.
- The MODULE_API macro used in a module is that module's (FOO_API in module Foo).
- No two reflected types share a name across the project (UHT error).
- UENUM(BlueprintType) is `enum class X : uint8`.
- UPROPERTY containers are not nested (TArray<TArray<...>>, TMap<..., TArray<...>>).
- BlueprintCallable / BlueprintPure / BlueprintImplementableEvent / BlueprintNativeEvent functions do not take
  unsupported integer types (uint16, uint32, uint64, int8, int16).
- BlueprintNativeEvent declared in a UCLASS has its _Implementation somewhere in the module.

Usage: python3 Tools/CodeChecks/check_uht.py [repo root]
"""
import os, re, sys

ROOT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..'))

def read(p):
    with open(p, 'rb') as f:
        return f.read().decode('utf-8-sig', errors='replace')

def strip(text):
    text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), text, flags=re.S)
    return re.sub(r'//[^\n]*', '', text)

modules = {}
for base in ('Plugins', 'Source'):
    for d, dn, fs in os.walk(os.path.join(ROOT, base)):
        dn[:] = [x for x in dn if x not in ('Binaries', 'Intermediate', 'Content', 'ThirdParty')]
        for fn in fs:
            if fn.endswith('.Build.cs'):
                modules[fn[:-9]] = d

problems = []
types = {}
BAD_BP_INT = re.compile(r'\b(uint16|uint32|uint64|int8|int16)\b')

for mod, mdir in modules.items():
    api = mod.upper() + '_API'
    impls = set()
    natives = []
    for d, _, fs in os.walk(mdir):
        for fn in fs:
            if not fn.endswith(('.h', '.cpp')):
                continue
            full = os.path.join(d, fn)
            rel = os.path.relpath(full, ROOT).replace(os.sep, '/')
            text = strip(read(full))
            text_nopragma = re.sub(r'^\s*#\s*pragma[^\n]*', '', text, flags=re.M)
            for m in re.finditer(r'\b([A-Z0-9_]+)_API\b', text_nopragma):
                macro = m.group(0)
                if macro != api and macro not in ('ENGINE_API', 'CORE_API', 'COREUOBJECT_API'):
                    problems.append(f'{rel}: uses {macro} in module {mod} (expected {api})')
            impls |= set(re.findall(r'\b(\w+)_Implementation\s*\(', text))
            if not fn.endswith('.h'):
                continue
            reflected = re.search(r'^\s*(UCLASS|USTRUCT|UENUM|UINTERFACE)\s*\(', text, re.M)
            includes = re.findall(r'^\s*#\s*include\s*[<"]([^">]+)[">]', text, re.M)
            gen = fn[:-2] + '.generated.h'
            if reflected:
                if gen not in includes:
                    problems.append(f'{rel}: reflected types but no #include "{gen}"')
                elif includes[-1] != gen:
                    problems.append(f'{rel}: "{gen}" is not the last include')
            # types
            for m in re.finditer(r'^\s*(UCLASS|USTRUCT|UINTERFACE)\s*\((?:[^()]|\([^()]*\))*\)\s*(class|struct)\s+(?:\w+_API\s+)?(\w+)', text, re.M):
                kind, name = m.group(1), m.group(3)
                types.setdefault(name, []).append(rel)
                body = text[m.end():m.end() + 4000]
                if not re.search(r'GENERATED_(BODY|UCLASS_BODY|USTRUCT_BODY|UINTERFACE_BODY|IINTERFACE_BODY)\s*\(', body.split('};')[0] if kind != 'UINTERFACE' else body):
                    problems.append(f'{rel}: {name} has no GENERATED_BODY')
            for m in re.finditer(r'^\s*UENUM\s*\(([^)]*)\)\s*enum\s+(class\s+)?(\w+)\s*(:\s*(\w+))?', text, re.M):
                types.setdefault(m.group(3), []).append(rel)
                if 'BlueprintType' in m.group(1) and m.group(5) != 'uint8':
                    problems.append(f'{rel}: UENUM(BlueprintType) {m.group(3)} must be "enum class {m.group(3)} : uint8"')
            for m in re.finditer(r'UPROPERTY\s*\((?:[^()]|\([^()]*\))*\)\s*([^;]+);', text):
                decl = m.group(1)
                if re.search(r'\b(TArray|TSet|TMap)\s*<[^;]*\b(TArray|TSet|TMap)\s*<', decl):
                    problems.append(f'{rel}: nested container in UPROPERTY: {decl.strip()[:90]}')
            for m in re.finditer(r'UFUNCTION\s*\(((?:[^()]|\([^()]*\))*)\)\s*([^;{]+?\))', text, re.S):
                spec, sig = m.group(1), m.group(2)
                if re.search(r'Blueprint(Callable|Pure|ImplementableEvent|NativeEvent)', spec) and BAD_BP_INT.search(sig):
                    problems.append(f'{rel}: Blueprint function uses a type Blueprint does not support: {" ".join(sig.split())[:110]}')
                if 'BlueprintNativeEvent' in spec and not re.search(r'^\s*UINTERFACE\s*\(', text, re.M):
                    name = re.findall(r'(\w+)\s*\(', sig)
                    if name:
                        natives.append((rel, name[0]))
    for rel, name in natives:
        if name not in impls:
            problems.append(f'{rel}: BlueprintNativeEvent {name} has no {name}_Implementation in module {mod}')

for name, where in types.items():
    if len(set(where)) > 1:
        problems.append(f'type {name} declared in several headers: {", ".join(sorted(set(where)))}')

for line in sorted(set(problems)):
    print(line)
print(f'{len(set(problems))} problem(s), {len(modules)} modules checked.')
sys.exit(1 if problems else 0)
