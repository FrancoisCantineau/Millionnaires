#!/usr/bin/env python3
"""The lines of the crew (Content/Python/crew_voices) against the project: every moment has something to say, tags,
{words}, tu / vous, elision, length, duplicates, speakers who cannot be there. -v prints how many lines each moment has."""
import collections, glob, os, re, sys

args = [a for a in sys.argv[1:] if a != '-v']
VERBOSE = '-v' in sys.argv
ROOT = args[0] if args else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'Content', 'Python'))
from crew_voices import book, lines_tu, table  # noqa: E402

MAX_LENGTH = 150        # two lines of subtitles
ENOUGH = 4              # generic things to say about a moment, all conditions together
problems = []
entries = book.entries()

tags = set()
for path in glob.glob(os.path.join(ROOT, 'Config', '**', '*.ini'), recursive=True):
    tags |= set(re.findall(r'Tag="([^"]+)"', open(path, encoding='utf-8', errors='replace').read()))
for path in glob.glob(os.path.join(ROOT, 'Plugins', '*', 'Config', '**', '*.ini'), recursive=True):
    tags |= set(re.findall(r'Tag="([^"]+)"', open(path, encoding='utf-8', errors='replace').read()))
for path in glob.glob(os.path.join(ROOT, 'Plugins', '*', 'Source', '**', '*.cpp'), recursive=True):
    tags |= set(re.findall(r'UE_DEFINE_GAMEPLAY_TAG\w*\(\s*\w+\s*,\s*"([^"]+)"', open(path, encoding='utf-8', errors='replace').read()))
known = {p for t in tags for p in ['.'.join(t.split('.')[:i + 1]) for i in range(t.count('.') + 1)]}

# --- Every moment has lines, every line has a moment ---
wanted = {t[1] for t in table.TRIGGERS} | set(table.ASKED) | {'Dispatch.' + d for d in table.DISPATCH}
said = collections.Counter(e['situation'] for e in entries if not e['about'])
problems += ['%s: nothing to say' % s for s in sorted(wanted - set(said))]
problems += ['%s: nothing asks for these lines (table.py)' % s for s in sorted({e['situation'] for e in entries} - wanted)]
problems += ['%s: only %d line(s), it will repeat itself' % (s, n) for s, n in sorted(said.items()) if n < ENOUGH]
problems += ['tag %s is declared nowhere' % t for t in sorted({t[0] for t in table.TRIGGERS} | {h[0] for h in table.HUSHES} | {a for e in entries for a in e['about']})
             if t not in known]
if len({e['id'] for e in entries}) != len(entries):
    problems.append('two entries are the same')
characters = {c[0] for c in table.CHARACTERS}
lists = open(os.path.join(ROOT, 'Plugins/Dispatch/Source/Dispatch/Public/Dispatch/Core/DispatchRadioLines.h'), encoding='utf-8').read()
problems += ['Dispatch.%s: UDispatchRadioLines has no such list' % d for d in table.DISPATCH if not re.search(r'TArray<FDispatchRadioLine> %s\b' % d, lists)]
ini = open(os.path.join(ROOT, 'Config', 'DefaultGame.ini'), encoding='utf-8-sig').read()
for c in characters:
    asset = re.search(r'\("%s", "([^"]+)"\)' % c, ini.partition('CrewVoicesRadioSettings]')[2].partition('\n[')[0])
    if not asset:
        problems.append('%s has no speaker in [/Script/CrewVoicesDialogueBridge.CrewVoicesRadioSettings]' % c)

# --- "vous" to the Officer, the same words with "tu" to a crewmate ---
problems += ['%s « %s »: no "tu" version (lines_tu.py)' % (e['id'], e['lines'][0][1]) for e in entries if 'tu' in e and not e['tu']]
used = {e['tu'] for e in entries if e.get('tu')}
problems += ['lines_tu.py « %s »: no such line any more' % body for body, tu in lines_tu.TU.items() if tu not in used]

# --- Each line ---
VOUS = re.compile(r"\b(vous|votre|vos)\b", re.I)
TU = re.compile(r"\b(tu|toi|ton|tes|te)\b|\bt'", re.I)
WORDS = {'Dispatch': {'Subject', 'Zone', 'Resource', 'Amount'}}
SUBJECT = {'Agent', 'Body', 'Relay'}
seen = {}
for e in entries:
    family = e['situation'].split('.')[0]
    speakers = [s for s, _ in e['lines']]
    where = e['id']
    if family == 'Dispatch' and len(e['lines']) > 1:
        problems.append('%s: a team says one line' % where)
    for name in (e['subject'], e['me']):
        if name and name not in characters:
            problems.append('%s: nobody is called %s' % (where, name))
        if name and name in speakers:
            problems.append('%s: write %s instead of %s' % (where, 'Listener' if name == e['me'] else 'Subject', name))
    if e['listener'] == 'Starter' and ('Listener' in speakers or e['me']):
        problems.append('%s: the Officer never answers' % where)
    # Someone else than the Officer is there for sure: a condition says so, or that one talks.
    crew_only = e['listener'] == 'Crew' or e['me'] or 'Listener' in speakers
    for speaker, text in e['lines']:
        spot = '%s « %s »' % (where, text)
        if len(text) > MAX_LENGTH:
            problems.append('%s: %d characters, cut it' % (spot, len(text)))
        allowed = WORDS.get(family, set()) | ({'Subject'} if family in SUBJECT else set()) | ({'Listener'} if crew_only else set())
        for word in re.findall(r'\{(\w*)\}', text):
            if word not in allowed:
                problems.append('%s: {%s} is not known here' % (spot, word))
        if re.search(r"(\b(de|que|jusque|lorsque|puisque|parce que|du|des|au|le|la|les|si)|\w')\s*\{", text, re.I):
            problems.append('%s: the word before {...} would need an elision or an article' % spot)
        if text.count('«') != text.count('»') or '  ' in text or not re.search(r'[.!?»]$', text) or re.search(r'[^\s.!?…][!?]', text):
            problems.append('%s: punctuation' % spot)
        if re.search(r'\bTheo\b', text):
            problems.append('%s: Théo has an accent' % spot)
        if not e['aside'] and family not in ('Dispatch',) and speaker not in ('Listener', 'Subject'):
            if VOUS.search(text) and not TU.search(text) and crew_only:
                problems.append('%s: "vous" to a crewmate' % spot)
            if TU.search(text) and not crew_only and not re.search(r'«[^»]*\b[Tt]u\b', text):
                problems.append('%s: "tu" to the Officer (to=crew, or aside)' % spot)
        if text in seen and len(text) > 12:
            problems.append('%s: already said in %s' % (spot, seen[text]))
        seen[text] = where

if VERBOSE:
    for s, n in sorted(said.items()):
        about = sum(1 for e in entries if e['situation'] == s and e['about'])
        print('  %-24s %3d%s' % (s, n, ' + %d about something' % about if about else ''))
    for c in table.CHARACTERS:
        print('  %-10s %3d lines' % (c[0], sum(1 for e in entries for s, _ in e['lines'] if s == c[0])))
for p in problems:
    print('  ' + p)
print('%d entries, %d lines, %d problem(s)' % (len(entries), sum(len(e['lines']) for e in entries), len(problems)))
sys.exit(1 if problems else 0)
