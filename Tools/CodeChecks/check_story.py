#!/usr/bin/env python3
"""The story of the ship (Content/Python/ship_story) against itself and the project: ids, tags, dates, lengths, who points to whom,
files and terminals, and every question can be answered. -v prints, zone by zone, what to place."""
import glob, os, re, sys

args = [a for a in sys.argv[1:] if a != '-v']
VERBOSE = '-v' in sys.argv
ROOT = args[0] if args else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'Content', 'Python'))
from ship_story import table, terminals  # noqa: E402

PAGE, FILE, LEAD, SAID = 900, 900, 180, 150     # characters: a page held in the hand, a file, a lead, a subtitle
COLUMNS = 44                                    # a menu line of the old screens
problems = []
say = problems.append

tags = set()
for path in glob.glob(os.path.join(ROOT, 'Config', '**', '*.ini'), recursive=True):
    tags |= set(re.findall(r'Tag="([^"]+)"', open(path, encoding='utf-8', errors='replace').read()))
for path in glob.glob(os.path.join(ROOT, 'Plugins', '*', 'Source', '**', '*.cpp'), recursive=True):
    tags |= set(re.findall(r'UE_DEFINE_GAMEPLAY_TAG\w*\(\s*\w+\s*,\s*"([^"]+)"', open(path, encoding='utf-8', errors='replace').read()))

fragments, threads = table.FRAGMENTS, {t['id']: t for t in table.THREADS}
stations = {t['id']: t for t in terminals.TERMINALS}
if len(table.BY_ID) != len(fragments):
    say('two fragments have the same id')
if table.GALA_DAY >= table.TODAY:
    say('the gala comes after today')

# --- Each fragment ---
pointed = {p for f in fragments for p in f.get('points', ())}
used = {'Story.Thread.' + t for t in threads}
for f in fragments:
    name, kind = f['id'], f['kind']
    if not re.fullmatch(r'[a-z0-9_]+', name):
        say('%s: lower case letters, digits and _ only (it is saved)' % name)
    if kind not in ('Paper', 'Object', 'Recorder', 'Terminal', 'Seen', 'Announcement', 'Told'):
        say('%s: unknown kind %s' % (name, kind))
    for t in f['threads']:
        if t not in threads:
            say('%s: no thread %s' % (name, t))
    for p in f.get('points', ()):
        if p not in table.BY_ID:
            say('%s points to %s, which does not exist' % (name, p))
    if name in pointed and not f.get('lead') and kind != 'Seen':
        say('%s: something points to it, it needs a lead' % name)
    if f.get('lead') and name not in pointed:
        say('%s: nothing points to it, its lead never shows' % name)
    if (kind == 'Terminal') != ('on' in f):
        say('%s: "on" goes with the kind Terminal' % name)
    if (kind in ('Seen', 'Announcement', 'Told')) != ('when' in f):
        say('%s: "when" goes with what comes by itself' % name)
    if kind in table.PLACED and not f['threads']:
        say('%s: to place by hand, and answers nothing' % name)
    if not f['title'] or not f['body']:
        say('%s: no title or no text' % name)
    limit = FILE if kind == 'Terminal' else PAGE
    if len(f['body']) > limit:
        say('%s: %d characters, %d at most' % (name, len(f['body']), limit))
    if len(f.get('lead', '')) > LEAD:
        say('%s: lead of %d characters, %d at most' % (name, len(f['lead']), LEAD))
    if 'day' in f and not 0 <= f['day'] <= table.TODAY:
        say('%s: day %d is not between the departure and today' % (name, f['day']))
    for day in map(int, re.findall(r'J\+(\d+)', f['body'])):
        # The clause of the brochure, the supplies to come and the priorities look ahead on purpose.
        if 'day' in f and day > f['day'] and day not in (90, 177, 365):
            say('%s: written on day %d, tells of day %d' % (name, f['day'], day))
    if '—' in f['body'] or '...' in f['body'] or f['body'].count('«') != f['body'].count('»'):
        say('%s: punctuation' % name)
    for speaker, words in f.get('spoken', ()):
        if len(words) > SAID:
            say('%s: spoken line of %d characters' % (name, len(words)))
    used |= {f['zone']} | set(f.get('teaches', ())) | ({f['when'][0]} | set(f['when'][1]) if 'when' in f else set())

# --- Each question ---
for t in table.THREADS:
    mine = [f['id'] for f in fragments if t['id'] in f['threads']]
    for name in t['must']:
        if name not in mine:
            say('%s: must have %s, which is not one of its fragments' % (t['id'], name))
        elif 'when' in table.BY_ID[name]:
            say('%s: must have %s, which the player can miss' % (t['id'], name))
    certain = [name for name in mine if 'when' not in table.BY_ID[name]]
    if len(certain) < t['needed']:
        say('%s: needs %d fragments, %d cannot be missed' % (t['id'], t['needed'], len(certain)))
    if len(t['must']) > t['needed']:
        say('%s: more fragments it must have than it needs' % t['id'])
    if not t.get('question') or not t.get('conclusion'):
        say('%s: no question or no conclusion' % t['id'])
    used |= set(t.get('teaches', ()))
problems += ['tag %s is declared nowhere' % t for t in sorted(used - tags)]

# --- The terminals ---
elsewhere = open(os.path.join(ROOT, 'Content', 'Python', 'terminals_content.py'), encoding='utf-8').read()
taught = {k for f in fragments for k in f.get('teaches', ())} | {k for t in table.THREADS for k in t.get('teaches', ())}
for f in fragments:
    if f.get('on') == 'Engineering' and '"DOCUMENT", target="%s"' % f['id'] not in elsewhere:
        say('%s: no line opens it in terminals_content.py' % f['id'])
    elif f.get('on') not in (None, 'Engineering') and f['on'] not in stations:
        say('%s: no terminal %s' % (f['id'], f['on']))
for s in stations.values():
    pages = {p[0]: p for p in s['pages']}
    files = {f['id'] for f in fragments if f.get('on') == s['id']}
    opened, reached = set(), {s['pages'][0][0]}
    if s['zone'] not in tags:
        say('%s: zone %s is declared nowhere' % (s['id'], s['zone']))
    for f in fragments:
        if f['id'] in files and f['zone'] != s['zone']:
            say('%s is in %s, its terminal in %s' % (f['id'], f['zone'], s['zone']))
    for page, title, body, lock, entries in s['pages']:
        if lock:
            if lock['knowledge'] not in taught:
                say('%s, %s: nothing teaches its password' % (s['id'], page))
            if lock['knowledge'] not in tags:
                say('%s: %s is declared nowhere' % (s['id'], lock['knowledge']))
        for label, kind, target, revealed in entries:
            if kind not in ('PAGE', 'DOCUMENT', 'EXIT', 'ENDING'):
                say('%s: "%s" has an unknown kind %s' % (s['id'], label, kind))
            if len(terminals.plain(label)) > COLUMNS:
                say('%s: "%s" is too long for the screen' % (s['id'], label))
            if kind == 'DOCUMENT':
                opened.add(target)
            elif kind == 'PAGE':
                reached.add(target)
            if revealed and revealed not in taught:
                say('%s: nothing reveals "%s"' % (s['id'], label))
    problems += ['%s: no line opens %s' % (s['id'], f) for f in sorted(files - opened)]
    problems += ['%s: %s is not one of its files' % (s['id'], f) for f in sorted(opened - files)]
    problems += ['%s: page %s does not exist' % (s['id'], p) for p in sorted(reached - set(pages))]
    problems += ['%s: no line leads to page %s' % (s['id'], p) for p in sorted(set(pages) - reached)]
    for f in files:
        odd = sorted({c for part in terminals.document(f)[1:5] for c in part if ord(c) > 126})
        if odd:
            say('%s: the old screen cannot print %s' % (f, ' '.join(odd)))

if VERBOSE:
    for zone in sorted({f['zone'] for f in fragments}):
        print('  ' + zone)
        for f in fragments:
            if f['zone'] == zone:
                print('    %-14s %-12s %-10s %s' % (f['id'], f['kind'], table.day_label(f), f['title']))
for p in problems:
    print('  ' + p)
print('%d fragments, %d to place by hand, %d questions, %d problem(s)' % (
    len(fragments), sum(f['kind'] in table.PLACED for f in fragments), len(threads), len(problems)))
sys.exit(1 if problems else 0)
