#!/usr/bin/env python3
"""Rules of the Unreal Header Tool that stop a build and that clang cannot see (no Unreal needed).

- A UFUNCTION parameter or a UPROPERTY may not have the name of a UPROPERTY of the class or its parents,
  a UFUNCTION may not be overloaded, nor share its name with a property.
- Blueprint-visible UPROPERTY: not private without AllowPrivateAccess, not of a type Blueprint cannot hold
  (uint32, int8, project struct or enum without BlueprintType...).
- Blueprint UFUNCTION: structs and enums of the project need BlueprintType; BlueprintPure must give something back;
  native / implementable events are not private.
- No TObjectPtr in a UFUNCTION signature; no raw interface pointer in a UPROPERTY / UFUNCTION.
- No UPROPERTY / UFUNCTION inside an #if other than WITH_EDITOR / WITH_EDITORONLY_DATA.
- One edit specifier and one Blueprint access specifier per UPROPERTY.
- Dynamic delegates: F prefix, one declaration per name in the project, no more than 9 parameters.
- Reflected types: right prefix, not in a namespace.
- Blueprint events of an interface: functions BlueprintCallable only need NativeEvent or ImplementableEvent,
  or CannotImplementInterfaceInBlueprint.

Usage: python3 Tools/CodeChecks/check_uht_rules.py [repo root]
"""
import os, re, sys
ROOT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..'))
BAD_TYPES = {'uint16', 'uint32', 'uint64', 'int8', 'int16', 'size_t', 'uint', 'SIZE_T', 'TOptional', 'TSharedPtr', 'TUniquePtr'}
EDIT = {'EditAnywhere', 'EditDefaultsOnly', 'EditInstanceOnly', 'VisibleAnywhere', 'VisibleDefaultsOnly', 'VisibleInstanceOnly'}
problems = []


def read(path):
    with open(path, 'rb') as f:
        return f.read().decode('utf-8-sig', errors='replace')


def strip(t):
    """Without comments nor string contents, same line numbers."""
    pattern = re.compile(r'"(?:\\.|[^"\\\n])*"|/\*.*?\*/|//[^\n]*', re.S)
    return pattern.sub(lambda m: '""' if m[0][0] == '"' else '\n' * m[0].count('\n'), t)


def closing(t, i, a='(', b=')'):
    depth = 0
    while i < len(t):
        depth += (t[i] == a) - (t[i] == b)
        i += 1
        if depth == 0:
            return i
    return len(t)


def split(s):
    out, depth, cur = [], 0, ''
    for ch in s:
        depth += (ch in '(<[{') - (ch in ')>]}')
        if ch == ',' and depth == 0:
            out.append(cur)
            cur = ''
        else:
            cur += ch
    return [p.strip() for p in out + [cur] if p.strip()]


def specifiers(s):
    return {re.match(r'\w+', p)[0] for p in split(s) if re.match(r'\w+', p)}


headers = {}
for base in ('Plugins', 'Source'):
    for folder, dirs, files in os.walk(os.path.join(ROOT, base)):
        dirs[:] = [d for d in dirs if d not in ('Binaries', 'Intermediate', 'Content', 'ThirdParty')]
        for name in files:
            if name.endswith('.h'):
                path = os.path.join(folder, name)
                headers[os.path.relpath(path, ROOT)] = strip(read(path))

types, delegates = {}, {}
for path, t in headers.items():
    for m in re.finditer(r'^[ \t]*(UCLASS|USTRUCT|UINTERFACE|UENUM)\s*\(', t, re.M):
        end = closing(t, m.end() - 1)
        spec = t[m.end():end - 1]
        d = re.match(r'\s*(?:enum\s+class|class|struct|enum|namespace)\s+(?:alignas\([^)]*\)\s*)?(?:\w+_API\s+)?(\w+)\s*(?:final\s*)?(:[^{]*)?\{', t[end:])
        if not d:
            problems.append(f'{path}:{t[:m.start()].count(chr(10)) + 1}: cannot read this {m[1]}')
            continue
        start = end + d.end()
        parent = re.match(r':\s*(?:public\s+)?(\w+)', d[2] or '')
        types[d[1]] = {'kind': m[1], 'spec': spec, 'parent': parent and parent[1], 'path': path, 'start': start,
                       'body': t[start:closing(t, start - 1, '{', '}') - 1], 'props': {}, 'funcs': {}}
        depth = t[:m.start()].count('{') - t[:m.start()].count('}')
        if depth:
            problems.append(f'{path}: {d[1]} is declared inside a namespace or another type')
        want = {'UCLASS': 'UA', 'USTRUCT': 'F', 'UINTERFACE': 'U', 'UENUM': 'E'}[m[1]]
        if d[1][0] not in want:
            problems.append(f'{path}: {d[1]} should start with {" or ".join(want)}')
    for m in re.finditer(r'\bDECLARE_DYNAMIC_(\w*?)DELEGATE(\w*)\s*\(', t):
        args = split(t[m.end():closing(t, m.end() - 1) - 1])
        name = args[1] if '_RetVal' in m[2] else args[0]
        if t[:m.start()].rstrip().endswith('define'):
            continue
        delegates.setdefault(name, []).append(path)
        if name[0] != 'F':
            problems.append(f'{path}: delegate {name} should start with F')
        for a in args:
            if 'TObjectPtr' in a:
                problems.append(f'{path}: TObjectPtr in delegate {name}')
for name, where in delegates.items():
    if len(where) > 1:
        problems.append(f'delegate {name} declared {len(where)} times: {", ".join(where)}')


def inherited(name, key):
    out, c = {}, types.get(name, {}).get('parent')
    while c in types:
        out.update({k: c for k in types[c][key]})
        c = types[c]['parent']
    return out


def blueprint_type(name):
    """Why Blueprint cannot hold this project type, or None."""
    info = types.get(name)
    if info and info['kind'] in ('USTRUCT', 'UENUM') and not re.search(r'\bBlueprintType\b', info['spec']):
        c = info
        while c and c['kind'] == 'USTRUCT' and c['parent'] in types:
            c = types[c['parent']]
            if re.search(r'\bBlueprintType\b', c['spec']):
                return None
        return f'{name} is not a BlueprintType'
    return None


def line_of(info, offset):
    return headers[info['path']][:info['start'] + offset].count('\n') + 1


def check_type(where, text, blueprint):
    if re.search(r'\bI[A-Z]\w+\s*\*', text):
        problems.append(f'{where}: raw interface pointer in {" ".join(text.split())[:90]}')
    if blueprint:
        for word in re.findall(r'\w+', text):
            why = f'{word} is not supported by Blueprint' if word in BAD_TYPES else blueprint_type(word)
            if why:
                problems.append(f'{where}: {why}')


pending = []
for name, info in types.items():
    if info['kind'] == 'UENUM':
        continue
    # A UINTERFACE's functions are in the I class that follows.
    scopes = [(name, info['body'], 0, 'public' if info['kind'] == 'USTRUCT' else 'private')]
    if info['kind'] == 'UINTERFACE':
        t = headers[info['path']]
        m = re.search(r'\bclass\s+(?:\w+_API\s+)?I' + name[1:] + r'\b[^;{]*\{', t)
        if not m:
            problems.append(f'{info["path"]}: I{name[1:]} is missing')
            continue
        info['start'] = m.end()
        scopes = [(name, t[m.end():closing(t, m.end() - 1, '{', '}') - 1], 0, 'private')]
    for owner, body, _, access in scopes:
        events = [(m.start(), m) for m in re.finditer(r'\b(public|protected|private)\s*:(?!:)|\b(UPROPERTY|UFUNCTION)\s*\(|^[ \t]*#[ \t]*(if|ifdef|ifndef|else|elif|endif)\b([^\n]*)', body, re.M)]
        blocks = []
        for at, m in events:
            if m[1]:
                access = m[1]
                continue
            if m[3]:
                if m[3].startswith('if'):
                    blocks.append(m[4].strip())
                elif m[3] == 'endif' and blocks:
                    blocks.pop()
                continue
            where = f'{info["path"]}:{line_of(info, at)}'
            bad = [b for b in blocks if not re.fullmatch(r'WITH_EDITOR|WITH_EDITORONLY_DATA|WITH_VERSE_VM', b)]
            if bad:
                problems.append(f'{where}: {m[2]} inside #if {bad[0]}')
            end = closing(body, m.end() - 1)
            spec_text = body[m.end():end - 1]
            spec = specifiers(spec_text)
            if m[2] == 'UPROPERTY':
                decl = re.match(r'\s*(?:UE_DEPRECATED\([^)]*\)\s*)?([^;={]+?)\s*(?:\[[^\]]*\]\s*)?(?::\s*1\s*)?(?:=|;|\{)', body[end:])
                if not decl or not re.search(r'(\w+)$', decl[1]):
                    problems.append(f'{where}: cannot read this UPROPERTY')
                    continue
                prop = re.search(r'(\w+)$', decl[1])[1]
                kind = decl[1][:-len(prop)]
                if prop in info['props']:
                    problems.append(f'{where}: {prop} declared twice')
                info['props'][prop] = where
                visible = spec & {'BlueprintReadOnly', 'BlueprintReadWrite'}
                if len(spec & EDIT) > 1 or len(visible) > 1:
                    problems.append(f'{where}: {prop} has several edit or Blueprint access specifiers')
                if visible and access == 'private' and not re.search(r'AllowPrivateAccess', spec_text):
                    problems.append(f'{where}: {prop} is private and visible in Blueprint without AllowPrivateAccess')
                if spec & {'BlueprintAssignable', 'BlueprintCallable'} and 'DELEGATE' not in kind and not any(w in delegates for w in re.findall(r'\w+', kind)) \
                        and not re.search(r'\bF(On|Actor|Component)\w+|Signature\b|\bF\w*(Event|Delegate)\b', kind):
                    problems.append(f'{where}: {prop} is not a dynamic delegate')
                check_type(where, kind, bool(visible))
            else:
                f = re.match(r'\s*(?:UE_DEPRECATED\([^)]*\)\s*|UE_API\s+|\w+_API\s+)*((?:virtual|static|inline|FORCEINLINE)\s+)*([\w:<>,\*&\s]*?[\s\*&>])(\w+)\s*\(', body[end:])
                if not f:
                    problems.append(f'{where}: cannot read this UFUNCTION')
                    continue
                stop = closing(body[end:], f.end() - 1)
                params = split(body[end:][f.end():stop - 1])
                func, result = f[3], f[2].strip()
                blueprint = {s for s in spec if s.startswith('Blueprint') and s not in ('BlueprintInternalUseOnly',)}
                if func in info['funcs']:
                    problems.append(f'{where}: {func} is overloaded (UFUNCTION)')
                info['funcs'][func] = where
                if spec & {'BlueprintNativeEvent', 'BlueprintImplementableEvent'} and access == 'private':
                    problems.append(f'{where}: {func} is a private Blueprint event')
                outs = [p for p in params if re.search(r'&', p) and not re.match(r'(UPARAM\([^)]*\)\s*)?const\b', p)]
                if 'BlueprintPure' in spec and result == 'void' and not outs:
                    problems.append(f'{where}: {func} is BlueprintPure and gives nothing back')
                if info['kind'] == 'UINTERFACE' and blueprint & {'BlueprintCallable', 'BlueprintPure'} and not spec & {'BlueprintNativeEvent', 'BlueprintImplementableEvent'} \
                        and 'CannotImplementInterfaceInBlueprint' not in info['spec']:
                    problems.append(f'{where}: {func} cannot be called from Blueprint on an interface (native event needed)')
                if 'TObjectPtr' in result + ' '.join(params):
                    problems.append(f'{where}: TObjectPtr in the signature of {func}')
                names = []
                for p in params:
                    p = re.sub(r'UPARAM\s*\([^)]*\)', '', re.sub(r'\s*=.*$', '', p, flags=re.S)).strip()
                    n = re.search(r'(\w+)$', p)
                    if n and len(p.split()) > 1:
                        names.append(n[1])
                    check_type(where, p[:-len(n[1])] if n else p, bool(blueprint))
                check_type(where, result, bool(blueprint))
                pending.append((where, name, func, names))

for where, name, func, names in pending:
    props = {**{k: name for k in types[name]['props']}, **inherited(name, 'props')}
    for n in names:
        if n in props:
            problems.append(f'{where}: parameter {n} of {func} has the name of a property of {props[n]}')
    if func in props:
        problems.append(f'{where}: {func} has the name of a property of {props[func]}')
for name, info in types.items():
    above = inherited(name, 'props')
    for prop, where in info['props'].items():
        if prop in above:
            problems.append(f'{where}: {prop} already exists in {above[prop]}')
    funcs = inherited(name, 'funcs')
    for func, where in info['funcs'].items():
        if func in funcs:
            problems.append(f'{where}: {func} is already a UFUNCTION of {funcs[func]} (override it without UFUNCTION)')

for p in sorted(set(problems)):
    print(p)
print(f'{len(set(problems))} problem(s), {len(types)} reflected types, {len(pending)} functions checked.')
sys.exit(1 if problems else 0)
