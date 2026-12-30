#!/usr/bin/env python3
"""Sound table of the ship (Content/Python/ship_sounds/table.py): everything there is named by text,
so a renamed class, property, function or file would only be a silence in game. Checks that
 - every sound of the table is in SourceArt/Audio/Placeholder/manifest.json, with its files;
 - looping slots, beds and voices get looping sounds, and the others do not;
 - the classes, sound properties and value functions exist in the C++;
 - the fields of the table exist in the C++ structs it fills;
 - Config/DefaultGame.ini points at sounds and assets the setup script makes.
Tags are covered by check_tags.py."""
import json, os, re, sys
ROOT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'Content', 'Python'))
sys.dont_write_bytecode = True
from ship_sounds import table

SOURCE = os.path.join(ROOT, 'SourceArt', 'Audio', 'Placeholder')
with open(os.path.join(SOURCE, 'manifest.json'), encoding='utf-8') as f:
    MANIFEST = json.load(f)
errors, used = [], set()


def error(text):
    errors.append(text)


def read(path):
    with open(path, encoding='utf-8-sig', errors='replace') as f:
        return f.read()


# ---- C++: class name -> (module, header text of the class) ----
CLASSES, STRUCTS = {}, {}
DECLARATION = re.compile(r'^(class|struct)\s+(?:[A-Z0-9_]+_API\s+)?([AUF]\w+)[^;{]*\{', re.M)
for base in ('Plugins', 'Source'):
    for folder, dirs, files in os.walk(os.path.join(ROOT, base)):
        dirs[:] = [d for d in dirs if d not in ('Binaries', 'Intermediate', 'Content')]
        for name in files:
            if not name.endswith('.h') or os.sep + 'Source' + os.sep not in folder + os.sep:
                continue
            text = read(os.path.join(folder, name))
            parts = (folder + os.sep).split(os.sep + 'Source' + os.sep)
            module = parts[-1].split(os.sep)[0]
            found = list(DECLARATION.finditer(text))
            for i, m in enumerate(found):
                body = text[m.start():found[i + 1].start() if i + 1 < len(found) else len(text)]
                (CLASSES if m.group(1) == 'class' else STRUCTS)[m.group(2)] = (module, body)


def find_class(path):
    """'/Script/Module.Name' -> body, or None (reported). Engine classes are trusted."""
    module, name = path[len('/Script/'):].split('.')
    if module == 'Engine':
        return ''
    for prefix in 'AU':
        if prefix + name in CLASSES:
            where, body = CLASSES[prefix + name]
            if where != module:
                error(f'{path}: the class is in module {where}')
            # With what it inherits from the project's own classes.
            parent = re.match(r'class[^:{]*:\s*public\s+(\w+)', body)
            while parent and parent.group(1) in CLASSES:
                inherited = CLASSES[parent.group(1)][1]
                body += inherited
                parent = re.match(r'class[^:{]*:\s*public\s+(\w+)', inherited)
            return body
    error(f'{path}: no such class')
    return None


def snake(name):
    """C++ property name -> Unreal's Python name."""
    if re.match(r'b[A-Z]', name):
        name = name[1:]
    return re.sub(r'(?<=[a-z0-9])(?=[A-Z])|(?<=[A-Z])(?=[A-Z][a-z])', '_', name).lower()


def fields(struct):
    return {snake(n) for n in re.findall(r'UPROPERTY\([^;]*?\)\s*[\w:<>, *]+?\s(\w+)\s*(?:=[^;]*)?;', STRUCTS[struct][1])}


# ---- Sounds ----
def sound(name, loop, where):
    used.add(name)
    if name not in MANIFEST:
        error(f'{where}: sound {name} is not in the manifest')
    elif loop is not None and MANIFEST[name]['loop'] != loop:
        error(f"{where}: {name} {'must' if loop else 'must not'} loop")


for name, entry in MANIFEST.items():
    for item in entry['files']:
        if not os.path.isfile(os.path.join(SOURCE, entry['group'], item['name'] + '.wav')):
            error(f"{entry['group']}/{item['name']}.wav is missing")
    if entry['attenuation'] != '2d' and entry['attenuation'] not in table.ATTENUATIONS:
        error(f"{name}: unknown attenuation {entry['attenuation']}")

# Slots the C++ starts and stops itself: a one-shot there would fall silent, a loop elsewhere would never end.
LOOP_SLOTS = {'ServoLoopSound', 'WarningSound', 'MoveSound', 'CrankSound', 'SlideLoop', 'TravelLoop', 'MinorKlaxon',
              'MajorKlaxon', 'CriticalKlaxon', 'StaticLoop', 'HumSound', 'RingSound', 'LineBedSound', 'RepairLoopSound', 'WorkLoopSound'}

for path, properties in table.SLOTS.items():
    body = find_class(path)
    for prop, name in properties.items():
        sound(name, prop in LOOP_SLOTS, f'{path}.{prop}')
        if body is not None and not re.search(r'USoundBase\s*>?>?\s*\*?\s*>?\s*' + prop + r'\b', body):
            error(f'{path}: no sound property {prop}')

EVENT_FIELDS, VOICE_FIELDS = fields('FSoundEventReaction'), fields('FSoundActorVoice')
PLACES = {'AT_EVENT', 'ON_SENDER', 'LISTENER', 'DISTANT'}
ids = set()
for entry in table.EVENTS + table.VOICES:
    if entry['id'] in ids:
        error(f"{entry['id']}: used twice")
    ids.add(entry['id'])
for entry in table.EVENTS + table.VOICES:
    if 'except_class' in entry:
        find_class(entry['except_class'])
for entry in table.EVENTS:
    where = 'event ' + entry['id']
    sound(entry['sound'], False, where)
    if entry['place'] not in PLACES:
        error(f"{where}: unknown place {entry['place']}")
    for key in set(entry) - {'id', 'tag', 'sound', 'place', 'volume', 'pitch'} - EVENT_FIELDS:
        error(f'{where}: FSoundEventReaction has no field {key}')
    # A 2D sound cannot come from somewhere, nor a placed one from inside the head.
    if entry['sound'] in MANIFEST and entry['place'] != 'LISTENER' and MANIFEST[entry['sound']]['attenuation'] == '2d':
        error(f'{where}: 2D sound played in the world')
for entry in table.VOICES:
    where = 'voice ' + entry['id']
    sound(entry['sound'], entry['mode'] == 'LOOP', where)
    for name in list(entry.get('surfaces', {}).values()) + [entry[k] for k in ('landing',) if k in entry]:
        sound(name, False, where)
    for key in set(entry) - {'id', 'target', 'mode', 'sound', 'value', 'range', 'volume', 'pitch'} - VOICE_FIELDS:
        error(f'{where}: FSoundActorVoice has no field {key}')
    body, function = find_class(entry['target']), entry.get('value')
    if body and function and function != 'speed' and not re.search(
            r'UFUNCTION\([^)]*Blueprint(?:Pure|Callable)[^;{]*?\b(?:float|double|bool|int32|E\w+)\s+' + function + r'\(\s*\)', body):
        error(f"{where}: {entry['target']} has no Blueprint function {function}() returning a number")

for name, entry in table.AMBIENCES.items():
    for layer in entry['beds']:
        sound(layer['sound'], True, 'ambience ' + name)
    for scare in entry['scares']:
        sound(scare['sound'], False, 'ambience ' + name)
surfaces = {s for v in table.VOICES for s in v.get('surfaces', {})}
for zone, reverb, volume, floor in table.AREAS:
    if reverb not in table.REVERBS:
        error(f'area {zone}: unknown reverb {reverb}')
    if floor not in surfaces:
        error(f'area {zone}: no footsteps on {floor}')

creature_fields = fields('FCreatureSounds')
for cries in [table.CREATURE_SOUNDS, *table.CREATURE_OWN_SOUNDS.values()]:
    for prop, name in cries.items():
        sound(name, False, 'creatures')
        if prop not in creature_fields:
            error(f'FCreatureSounds has no field {prop}')
scripts = ''.join(read(os.path.join(ROOT, 'Content', 'Python', f)) for f in os.listdir(os.path.join(ROOT, 'Content', 'Python')) if f.endswith('_setup.py'))
for asset in table.CREATURE_OWN_SOUNDS:
    if f'"{asset}"' not in scripts:
        error(f'CREATURE_OWN_SOUNDS names {asset}, which no setup script makes')
for owner, props in list(table.CREATURE_BEHAVIORS.items()) + list(table.SERVICE_TASKS.items()) + [('ServiceAutomatonProfile', table.SERVICE_SOUNDS)]:
    body = CLASSES.get('U' + owner, (None, ''))[1]
    known = {snake(n) for n in re.findall(r'USoundBase>+\s+(\w+)', body)}
    for prop, name in props.items():
        sound(name, prop == 'scrub_sound', owner)
        if prop not in known:
            error(f'{owner} has no sound {prop}')
sound(table.WEAPON_SOUND, False, 'weapons')
sound(table.MELEE_SOUND, False, 'weapons')

# ---- Config ----
config, section = {}, None
for line in read(os.path.join(ROOT, 'Config', 'DefaultGame.ini')).splitlines():
    if line.startswith('['):
        section = line.strip()[1:-1]
    elif section:
        config.setdefault(section, []).append(line)
for section, properties in table.SETTINGS.items():
    body = find_class(section)
    for prop, name in properties.items():
        sound(name, prop in LOOP_SLOTS, f'{section}.{prop}')
        if body is not None and not re.search(r'USoundBase\s*>\s*' + prop + r'\b', body):
            error(f'{section}: no sound setting {prop}')
        if name in MANIFEST:
            file_name = MANIFEST[name]['files'][0]['name']
            wanted = f"{prop}={table.SOUND_DIR}/{MANIFEST[name]['group']}/{file_name}.{file_name}"
            if wanted not in config.get(section, []):
                error(f'DefaultGame.ini [{section}]: expected {wanted}')
made = {f'{table.DATA_DIR}/DA_Ambience_{n}' for n in table.AMBIENCES} | {f'{table.DATA_DIR}/DA_Sounds_Ship'}
named = set()
for section, lines in config.items():
    for line in lines:
        for path in re.findall(re.escape(table.DATA_DIR) + r'/\w+', line):
            named.add(path)
            if path not in made:
                error(f'DefaultGame.ini [{section}]: {path} is made by nothing')
for path in made - named:
    error(f'{path} is made but no config uses it')
voices = {v['id'] for v in table.VOICES}
for line in config.get('/Script/SoundReactions.SoundReactionsSettings', []):
    if line.startswith('VoiceDistances='):
        for name in re.findall(r'\("?(\w+)"?,', line):
            if name not in voices:
                error(f'DefaultGame.ini: VoiceDistances names {name}, which is no voice')
    if line.startswith('SurfaceKeywords='):
        for name in re.findall(r',\s*"?(\w+)"?\)', line):
            if name not in surfaces:
                error(f'DefaultGame.ini: SurfaceKeywords names {name}, without footsteps')

for name in sorted(set(MANIFEST) - used):
    error(f'{name} is made but plays nowhere')
for text in errors:
    print(text)
print(f'{len(MANIFEST)} sound(s), {len(table.EVENTS)} event(s), {len(table.VOICES)} voice(s), {len(errors)} problem(s)')
sys.exit(1 if errors else 0)
