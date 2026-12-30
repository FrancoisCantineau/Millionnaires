#!/usr/bin/env python3
"""The end of the game (Content/Python/ship_story/endings.py) against itself and the project: ids, tags, facts, lengths, then every
game that can lead there is played: with or without Isadora Lenoir, from each place, whatever was counted. -v prints the epilogues."""
import glob, itertools, os, re, sys

args = [a for a in sys.argv[1:] if a != '-v']
VERBOSE = '-v' in sys.argv
ROOT = args[0] if args else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'Content', 'Python'))
from ship_story import endings, table, terminals  # noqa: E402

COLUMNS, PAGE, ANSWER = 44, 330, 420    # a menu line of the old screens, a page of an epilogue, what a screen shows without scrolling
problems = []
say = problems.append

declared = set()
for path in glob.glob(os.path.join(ROOT, 'Config', '**', '*.ini'), recursive=True):
    declared |= set(re.findall(r'Tag="([^"]+)"', open(path, encoding='utf-8', errors='replace').read()))
for path in glob.glob(os.path.join(ROOT, 'Plugins', '*', 'Source', '**', '*.cpp'), recursive=True):
    declared |= set(re.findall(r'UE_DEFINE_GAMEPLAY_TAG\w*\(\s*\w+\s*,\s*"([^"]+)"', open(path, encoding='utf-8', errors='replace').read()))

stages = {s['id']: s for s in endings.STAGES}
epilogues = {e['id']: e for e in endings.EPILOGUES}
choices = [c for s in endings.STAGES for c in s.get('choices', ())]
ids = [c['id'] for c in choices]
if len(stages) != len(endings.STAGES) or len(epilogues) != len(endings.EPILOGUES) or len(set(ids)) != len(ids):
    say('an id is used twice')
offered = {e[2] for t in terminals.TERMINALS for p in t['pages'] for e in p[4] if e[1] == 'ENDING'}
if offered != set(endings.PLACES):
    say('places %s, but the terminals offer %s' % (sorted(endings.PLACES), sorted(offered)))

# --- Tags, and who teaches what ---
deals = open(os.path.join(ROOT, 'Content', 'Python', 'sabotage_content.py'), encoding='utf-8').read()
by_story = {k for t in table.THREADS for k in t.get('teaches', ())}
by_deals = set(re.findall(r'"(Knowledge\.[\w.]+)"', ' '.join(re.findall(r'reward_teach\(([^)]*)\)', deals))))
by_stages = {k for s in endings.STAGES for k in s.get('teaches', ())}
needed = set(endings.STARTS_WITH) | {n['knows'] for c in choices for n in c.get('needs', ())}
problems += ['nothing teaches %s' % k for k in sorted(needed - by_story - by_deals)]
used = needed | by_stages | {e for _, e, _ in endings.COUNTERS} | {t for x in endings.STAGES + choices for t in x.get('tags', ())}
problems += ['tag %s is declared nowhere' % t for t in sorted(used - declared)]
for key in ('once_known', 'until_known'):
    for k in re.findall(key + r'="([^"]+)"', deals):
        if k not in by_stages:
            say('a deal waits for %s, which no stage teaches' % k)

# --- Words ---
facts = {f for f, _, _ in endings.COUNTERS} | set(ids)
def words(where, body, limit):
    if len(body) > limit:
        say('%s: %d characters, %d at most' % (where, len(body), limit))
    if '—' in body or '...' in body or body.count('«') != body.count('»'):
        say('%s: punctuation' % where)
for x in endings.STAGES + choices:
    for key in ('title', 'label'):
        if len(terminals.plain(x.get(key, ''))) > COLUMNS - 12:     # room for "RETENU", "DANS 24 H"
            say('%s: "%s" leaves no room for its state' % (x['id'], x[key]))
    for key in ('body', 'confirm', 'result'):
        words('%s, %s' % (x['id'], key), x.get(key, ''), ANSWER)
    odd = sorted({c for key in ('title', 'body', 'label', 'confirm', 'result') for c in terminals.plain(x.get(key, '')) if ord(c) > 126})
    if odd:
        say('%s: the old screen cannot print %s' % (x['id'], ' '.join(odd)))
crew = r'\b(Mara|Ilya|Sofia|Théo|Theo|Nadia|Bram|Officier)\b'
for e in endings.EPILOGUES:
    for text, *conditions in e['pages']:
        words('%s « %s »' % (e['id'], text[:30]), text, PAGE)
        if re.search(crew, text):
            say('%s: names someone of the crew, who may be dead: « %s »' % (e['id'], text[:40]))
        for fact, least, most in conditions:
            if fact not in facts:
                say('%s: nothing counts %s' % (e['id'], fact))

# --- Every game that can lead there ---
def offers(stage, place, known):
    for c in stage.get('choices', ()):
        if c.get('places') and place not in c['places']:
            continue
        missing = [n for n in c.get('needs', ()) if n['knows'] not in known and place not in n.get('not_at', ())]
        if not missing:
            yield c

def play(place, known):
    """Epilogues reached from this place, with the choices that led there."""
    found, todo, seen = {}, [(endings.STAGES[0]['id'], ())], set()
    while todo:
        name, path = todo.pop()
        if (name, path) in seen or len(path) > 6:
            continue
        seen.add((name, path))
        reached.add(name)
        if name not in stages:
            say('no stage %s' % name)
            continue
        stage = stages[name]
        if stage.get('hours'):
            if stage.get('choices'):
                say('%s waits and offers choices' % name)
            todo.append((stage['then'], path))
        for c in offers(stage, place, known):
            if not c.get('goes_to') and not c.get('ending'):
                say('%s does nothing' % c['id'])
            if c.get('ending'):
                if c['ending'] not in epilogues:
                    say('no epilogue %s' % c['ending'])
                else:
                    found.setdefault(c['ending'], set()).add(path + (c['id'],))
            if c.get('goes_to'):
                todo.append((c['goes_to'], path + (c['id'],)))
    return found

reached, games = set(), 0
start = set(endings.STARTS_WITH)
everything = start | needed
everywhere = {}
for size in range(len(everything - start) + 1):
    for more in itertools.combinations(sorted(everything - start), size):
        for place in endings.PLACES:
            for ending, paths in play(place, start | set(more)).items():
                everywhere.setdefault(ending, set()).update(paths)
if not play(endings.BEACON, start):
    say('without Isadora Lenoir and with nothing else understood, the beacon leads nowhere')
if set(play(endings.BEACON, everything - {'Knowledge.Story.Signature'})) != set(epilogues):
    say('some ending cannot be reached without the signature')
problems += ['nothing leads to the stage %s' % s for s in sorted(set(stages) - reached)]
problems += ['nothing leads to the epilogue %s' % e for e in sorted(set(epilogues) - set(everywhere))]

counted = [f for f, _, _ in endings.COUNTERS]
for ending, paths in sorted(everywhere.items()):
    lengths = set()
    for path in paths:
        for values in itertools.product((0, 1, 3), repeat=len(counted)):
            state = dict(zip(counted, values), **{c: 1 for c in path})
            shown = [t for t, *conditions in epilogues[ending]['pages']
                     if all(state.get(f, 0) >= least and (most < 0 or state.get(f, 0) <= most) for f, least, most in conditions)]
            lengths.add(len(shown))
            games += 1
    if len(lengths) > 1:
        say('%s: from %d to %d pages, one subject is told twice or not at all' % (ending, min(lengths), max(lengths)))
    print('  %-8s %d way(s) to reach it, %d pages' % (ending, len(paths), max(lengths)))

if VERBOSE:
    for e in endings.EPILOGUES:
        print('\n=== %s' % e['title'])
        for text, *conditions in e['pages']:
            print('--- %s\n%s' % (' '.join('%s %s' % ('not' if m == 0 else 'if', f) for f, _, m in conditions), text))
for p in sorted(set(problems)):
    print('  ' + p)
print('%d stages, %d choices, %d epilogues, %d games tried, %d problem(s)' % (len(stages), len(ids), len(epilogues), games, len(set(problems))))
sys.exit(1 if problems else 0)
