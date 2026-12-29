#!/usr/bin/env python3
"""The tutorial (Content/Python/first_shift) against the project: tags declared and events really published, input
actions, cues, order of the lessons, every beat bounded, how the texts are written; then the first half hour played by
a few kinds of players (Tools/Onboarding/walkthrough.py): nobody is left waiting, nobody is talked to death."""
import glob, os, re, sys

args = [a for a in sys.argv[1:] if not a.startswith('-')]
ROOT = args[0] if args else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path[:0] = [os.path.join(ROOT, 'Content', 'Python'), os.path.join(ROOT, 'Tools', 'Onboarding')]
from first_shift.lessons import LESSONS  # noqa: E402
from first_shift.scenario import BEATS  # noqa: E402
import walkthrough  # noqa: E402

MAX_LINE, MAX_SCREEN, MAX_GUIDE = 150, 80, 190
problems = []


def read(path):
    return open(path, encoding='utf-8-sig', errors='replace').read()


# --- What the project has ---
ini = read(os.path.join(ROOT, 'Config', 'DefaultGame.ini'))
tags = set(re.findall(r'Tag="([^"]+)"', read(os.path.join(ROOT, 'Config', 'DefaultGameplayTags.ini'))))
sources = {p: read(p) for top in ('Plugins/*/Source', 'Source') for p in glob.glob(os.path.join(ROOT, top, '**', '*.cpp'), recursive=True)}
defined = {}            # tag -> its C++ names
for path, text in sources.items():
    for name, tag in re.findall(r'UE_DEFINE_GAMEPLAY_TAG\w*\(\s*(\w+)\s*,\s*"([^"]+)"', text):
        defined.setdefault(tag, set()).add(name)
used = {}
for text in sources.values():
    body = re.sub(r'UE_DEFINE_GAMEPLAY_TAG\w*\([^;]*;', '', text)
    for word in set(re.findall(r'\b(?:TAG_)?\w*Event_\w+', body)):
        used[word] = used.get(word, 0) + 1
# Input actions a script creates: it must run before onboarding_setup, else the hint shows « ? » for its key.
order = re.findall(r'^    \("(\w+)"', read(os.path.join(ROOT, 'Content', 'Python', 'game_setup', 'order.py')), re.M)
scripts = ''.join(read(os.path.join(ROOT, 'Content', 'Python', n + '.py')) for n in order[:order.index('onboarding_setup')])


def check_tag(where, tag):
    if tag not in tags and tag not in defined:
        problems.append('%s: tag %s is declared nowhere' % (where, tag))
    elif tag.startswith('Event.') and tag in defined and not any(used.get(n) for n in defined[tag]):
        problems.append('%s: nothing publishes %s' % (where, tag))


def check_condition(where, c):
    for tag in list(c.get('since', [])) + list(c.get('until', [])):
        check_tag(where, tag)
    if c['is'] == 'before' and c['beat'] not in {b['id'] for b in BEATS}:
        problems.append('%s: no beat %s' % (where, c['beat']))
    if c['is'] == 'not':
        check_condition(where, c['of'])


def check_trigger(where, t):
    if t['on'] == 'condition':
        check_condition(where, t['condition'])
    else:
        for tag in [t['tag']] + list(t.get('required', [])):
            check_tag(where, tag)


# --- Texts ---
def check_text(where, text, longest):
    spot = '%s « %s »' % (where, text)
    if len(text) > longest:
        problems.append('%s: %d characters, %d at most' % (spot, len(text), longest))
    if re.search(r'[^\s][!?:;»]|«\S', re.sub(r'\d:\d', '', text)):
        problems.append('%s: a space goes before ! ? : ; and inside « »' % spot)
    if re.search(r"\b(tu|toi|ton|tes|te)\b|\bt'", text, re.I):
        problems.append('%s: MERIDIAN says vous' % spot)
    if '...' in text or '—' in text:
        problems.append('%s: no ... nor long dash' % spot)


def check_keys(where, text, key):
    for token in re.findall(r'\{(\w*)\}', text):
        if token == 'Key':
            if not key:
                problems.append('%s « %s »: {Key} of which action?' % (where, text))
        elif not any('RegisterTextToken(this, TEXT("%s")' % token in s for s in sources.values()):
            problems.append('%s « %s »: nobody gives {%s}' % (where, text, token))
    if key and not (os.path.exists(os.path.join(ROOT, 'Content/30-Game_Settings/Input/Actions', key + '.uasset')) or '"%s"' % key in scripts):
        problems.append('%s: no input action %s before onboarding_setup (game_setup/order.py)' % (where, key))


# --- Lessons ---
ids = [e['id'] for e in LESSONS]
problems += ['%s: twice' % i for i in sorted(set(ids)) if ids.count(i) > 1]
declared = {t[len('Onboarding.Lesson.'):] for t in tags if t.startswith('Onboarding.Lesson.')}
problems += ['Onboarding.Lesson.%s: declared in DefaultGameplayTags.ini, no such lesson' % i for i in sorted(declared - set(ids))]
orders = [e['order'] for e in LESSONS if e['guide']]
problems += ['order %d: two lessons at the same place of the page' % o for o in sorted(set(orders)) if orders.count(o) > 1]
opened = {x for b in BEATS for x in b['lessons']}
for e in LESSONS:
    where = e['id']
    check_tag(where, 'Onboarding.Lesson.' + e['id'])
    for t in e['when'] + e['close'] + e['stuck'] + e['proof']:
        check_trigger(where, t)
    for c in e['hold']:
        check_condition(where, c)
    if not e['proof']:
        problems.append('%s: nothing proves it' % where)
    if not e['when'] and e['id'] not in opened:
        problems.append('%s: never opens' % where)
    if e['lasts'] and not e['hold']:
        problems.append('%s: lasts without hold does nothing' % where)
    if e['fresh'] is False and any(t in e['proof'] for t in e['when']):
        problems.append('%s: the same event opens it and proves it' % where)
    for p in e['after']:
        if p not in ids:
            problems.append('%s: no lesson %s' % (where, p))
        elif ids.index(p) > ids.index(e['id']):
            problems.append('%s: write %s before it' % (where, p))        # also forbids circles
    hints = list(e['hints']) + ([e['reminder'][1]] if e['reminder'] else [])
    if not e['hints']:
        problems.append('%s: no hint' % where)
    for h in hints:
        if not (h['say'] or h['screen'] or h['show']):
            problems.append('%s: an empty hint' % where)
        if h['say']:
            check_text(where, h['say'], MAX_LINE)
        if h['screen']:
            check_text(where, h['screen'], MAX_SCREEN)
            check_keys(where, h['screen'], h['key'])
        for anchor in h['show']:
            check_tag(where, anchor)
    if e['ack']:
        check_text(where, e['ack'], MAX_LINE)
    if e['guide']:
        check_text(where, e['guide'], MAX_GUIDE)
        check_keys(where, e['guide'], e['key'])
    for text in [h['say'] for h in hints] + [h['screen'] for h in hints] + [e['ack'], e['guide']]:
        if text and 'Officier' in text:
            problems.append('%s « %s »: after a relay the player is someone else' % (where, text))

# --- Scenario ---
gone_out = False        # the player may have died and changed body from there on
for b in BEATS:
    where = 'beat ' + b['id']
    if b['most'] <= 0:
        problems.append('%s: waits for ever, give it `most`' % where)
    if b['least'] > b['most']:
        problems.append('%s: least > most' % where)
    for x in b['lessons']:
        if x not in ids:
            problems.append('%s: no lesson %s' % (where, x))
    for t in b['until']:
        check_trigger(where, t)
    for a in b['start'] + b['end']:
        if a['do'] == 'cue' and not re.search(r'Cue="%s"|\("%s",' % (a['name'], a['name']), ini):
            problems.append('%s: nothing answers the cue %s (DefaultGame.ini)' % (where, a['name']))
        if a['do'] == 'say':
            check_text(where, a['text'], MAX_LINE)
            if gone_out and 'Officier' in a['text']:
                problems.append('%s « %s »: after a relay the player is someone else' % (where, a['text']))
        if a['do'] == 'call':
            for tag, text in list(a['answers'].items()) + [(None, a['opening'])]:
                check_text(where, text, MAX_LINE)
                if tag:
                    check_tag(where, tag)
            if not any(t.get('name') == a['missed_cue'] for t in b['until']):
                problems.append('%s: a call that cannot be placed must end it (%s)' % (where, a['missed_cue']))
    gone_out |= b['id'] == 'Sortie'

# --- The first half hour, played ---
if not problems:
    for name in walkthrough.PLAYERS:
        game = walkthrough.play(name)
        if game.beat < len(BEATS):
            problems.append('player %s: still in %s after %d minutes' % (name, BEATS[game.beat]['id'], game.length / 60))
        seen = game.beats.get('Sortie')
        if not seen or seen[0] > 360:
            problems.append('player %s: the first breakdown is not on the dashboard after 6 minutes' % name)
        if game.mode == 'off' and game.lines:
            problems.append('player %s: MERIDIAN talks with the advice turned off' % name)
        lines = [t for t, _ in game.lines]
        if max([sum(t <= u < t + 120 for u in lines) for t in lines] or [0]) > 8:
            problems.append('player %s: more than 8 lines in two minutes' % name)

for p in problems:
    print(p)
print('%d problem(s), %d lessons, %d beats, %d players.' % (len(problems), len(LESSONS), len(BEATS), len(walkthrough.PLAYERS)))
sys.exit(1 if problems else 0)
