"""Everything the player can read, gathered without Unreal: content scripts, ship plan, config, C++ defaults."""
import ast, csv, glob, io, json, os, re, subprocess, sys, tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
TEXTS = os.path.join(ROOT, 'Content', 'Texts')
TABLE = os.path.join(TEXTS, 'Game.csv')
COLUMNS = ['Namespace', 'Key', 'Source', 'Translation', 'Where']
INTERFACE = 'interface'

# Which translation file a text goes in: by the script that writes it.
FILES = {
    'crew_voices_content.py': 'voices', 'story_content.py': 'story', 'terminals_content.py': 'story', 'onboarding_setup.py': 'tutorial',
    'missions_content.py': 'missions', 'campaign_content.py': 'missions', 'incidents_content.py': 'missions',
    'dispatch_content.py': 'dispatch', 'dispatch_supplies_content.py': 'dispatch', 'crew_moments_setup.py': 'crew', 'crew_talents_content.py': 'crew',
    'service_setup.py': 'crew', 'sabotage_content.py': 'crew', 'ship-plan.json': 'map', 'deckmap_setup.py': 'map',
}

sys.path.insert(0, os.path.join(ROOT, 'Content', 'Python'))


def key_of(words, context=''):
    """The rule of Content/Python/game_text.py and of GameText::KeyOf (that module imports unreal, so it is written again here)."""
    import hashlib
    return hashlib.sha1((context + '|' + words if context else words).encode('utf-8')).hexdigest()[:12]


def escape(text):
    return text.replace('\r', '').replace('\n', '\\n').replace('\t', '\\t')


def unescape(text):
    return text.replace('\\n', '\n').replace('\\t', '\t')


def content_texts():
    """[(words, context, script)] of the assets, in the order the scripts write them."""
    path = os.path.join(tempfile.mkdtemp(), 'texts.json')
    run = subprocess.run([sys.executable, os.path.join(ROOT, 'Tools', 'CodeChecks', 'check_content_scripts.py'), '--texts=' + path],
                         capture_output=True, text=True)
    if not os.path.exists(path):
        raise SystemExit('check_content_scripts.py failed:\n' + run.stdout[-2000:] + run.stderr[-2000:])
    with open(path, encoding='utf-8') as f:
        found = [(t['words'], t['context'], t['from']) for t in json.load(f)]
    # apply_retouches.py is run by hand, once: the checker does not run it.
    with open(os.path.join(ROOT, 'Content', 'Python', 'apply_retouches.py'), encoding='utf-8') as f:
        for node in ast.parse(f.read()).body:
            if isinstance(node, ast.Assign) and node.targets[0].id == 'ITEMS':
                for item in ast.literal_eval(node.value):
                    found += [(words, '', 'apply_retouches.py') for words in item[1:3]]
    # Names of the plan, linked to the table by the importer (GameText::FromTables). Its notes are never shown.
    with open(os.path.join(ROOT, 'Docs', 'ShipMap', 'ship-plan.json'), encoding='utf-8') as f:
        for deck in json.load(f)['decks']:
            names = [deck.get('name')] + [r.get('name') for r in deck.get('rooms', [])] + [m.get('label') for m in deck.get('marks', []) if m.get('id')]
            found += [(name, '', 'ship-plan.json') for name in names if name and name.strip()]
    seen, out = set(), []
    for words, context, where in found:
        if (words, context) not in seen:
            seen.add((words, context))
            out.append((words, context, where))
    return out


def decode_cpp(raw):
    raw = ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', raw))
    return re.sub(r'\\(u[0-9A-Fa-f]{4}|.)', lambda m: chr(int(m[1][1:], 16)) if m[1][0] == 'u' and len(m[1]) == 5 else
                  {'n': '\n', 't': '\t'}.get(m[1], m[1]), raw)


def config_texts():
    """[(namespace, key, words)] of the config."""
    out = []
    for path in sorted(glob.glob(os.path.join(ROOT, 'Config', '*.ini'))):
        with open(path, encoding='utf-8-sig', errors='replace') as f:
            for line in f:
                if not line.lstrip().startswith(';'):
                    for m in re.finditer(r'NSLOCTEXT\("([^"]*)",\s*"([^"]*)",\s*("(?:[^"\\]|\\.)*")\)', line):
                        out.append((m[1], m[2], decode_cpp(m[3])))
    return out


def cpp_sources():
    for path in glob.glob(os.path.join(ROOT, 'Plugins', '*', 'Source', '**', '*.*'), recursive=True):
        if path.endswith(('.cpp', '.h')):
            with open(path, encoding='utf-8-sig', errors='replace') as f:
                yield path, f.read()


def cpp_defaults():
    """{key: English words} of the texts that a plugin looks up in the Game Texts."""
    out = {}
    for path, text in cpp_sources():
        for m in re.finditer(r'TEXT\("([\w.]+)"\)\s*,\s*(?:LOCTEXT\(\s*"[^"]*"|NSLOCTEXT\(\s*"[^"]*",\s*"[^"]*")\s*,\s*((?:"(?:[^"\\]|\\.)*"\s*)+)\)', text):
            out.setdefault(m[1], decode_cpp(m[2]))
    return out


def read(path):
    if not os.path.exists(path):
        return []
    with open(path, encoding='utf-8', newline='') as f:
        return list(csv.DictReader(f))


def render(rows, columns):
    out = io.StringIO()
    writer = csv.DictWriter(out, columns, lineterminator='\n')
    writer.writeheader()
    writer.writerows(rows)
    return out.getvalue()


def languages():
    return sorted(d for d in os.listdir(TEXTS) if os.path.isdir(os.path.join(TEXTS, d)))


def table_rows(content):
    return [{'Key': key_of(words, context), 'SourceString': escape(words)} for words, context, where in content]


def expected(content):
    """{file: [row without translation]} for a language."""
    files = {}
    for words, context, where in content:
        files.setdefault(FILES.get(where, 'content'), []).append(
            {'Namespace': 'Game', 'Key': key_of(words, context), 'Source': escape(words), 'Where': where + (f' ({context})' if context else '')})
    seen = set()
    for namespace, key, words in config_texts():
        if (namespace, key) not in seen and words.strip():
            seen.add((namespace, key))
            files.setdefault(INTERFACE, []).append({'Namespace': namespace, 'Key': key, 'Source': escape(words), 'Where': 'DefaultGame.ini'})
    return files
