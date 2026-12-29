#!/usr/bin/env python3
"""Plays the first half hour of the tutorial (Content/Python/first_shift) without Unreal, for a few kinds of players,
and prints what they hear and see, when. The rules are those of UOnboardingSubsystem, rewritten here: when one
changes, change the other. The world around (missions, crew, creatures) is a short script, not a simulation.

  python3 Tools/Onboarding/walkthrough.py            the summary of every player
  python3 Tools/Onboarding/walkthrough.py suit       one player, minute by minute
"""
import os, re, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'Content', 'Python'))
from first_shift.lessons import LESSONS  # noqa: E402
from first_shift.scenario import BEATS  # noqa: E402

STEP = 0.25
ini = open(os.path.join(ROOT, 'Config', 'DefaultGame.ini'), encoding='utf-8-sig').read().partition('[/Script/Onboarding.OnboardingSettings]')[2].partition('\n[')[0]


def setting(name, default):
    found = re.search(r'^%s=([\d.]+)' % name, ini, re.M)
    return float(found.group(1)) if found else default


LINE_GAP = setting('MinSecondsBetweenLines', 6.0)
LESSON_GAP = setting('MinSecondsBetweenLessons', 0.0)
STUCK_GAP = setting('MinSecondsBetweenStruggleSteps', 4.0)
QUIET = setting('QuietSeconds', 8.0)
QUIET_EVENTS = set(re.findall(r'^\+QuietEvents=(\S+)', ini, re.M))


class Play:
    """One game. `player` is a function (play, what, detail) called for every event, hint and beat; it plans what the
    player does with play.after(seconds, function)."""

    def __init__(self, player, mode='full', console=True, length=2700.0):
        self.now, self.mode, self.console, self.length = 0.0, mode, console, length
        self.log, self.plans, self.last = [], [], {}
        self.dark = self.hurt = False
        self.state = {e['id']: 'dormant' for e in LESSONS}
        self.open, self.waiting, self.watch = {}, {}, {}
        self.beat, self.beat_at, self.beat_done, self.next_beat, self.queue = -1, 0.0, False, 0.0, []
        self.quiet = self.last_line = self.last_hint = -1e9
        self.last_lesson, self.beats, self.lines, self.busy = None, {}, [], False
        self.player = player

    # --- For the player and the world ---
    def after(self, seconds, act):
        self.plans.append((self.now + seconds, len(self.log), act))

    def event(self, tag, *required, name=None):
        self.queue.append(('event', tag, required, name))

    def press(self, tag):
        self.queue.append(('input', tag, (), None))

    def note(self, kind, text):
        self.log.append((self.now, kind, text))

    # --- The rules ---
    def met(self, c):
        kind = c['is']
        if kind == 'dark':
            return self.dark
        if kind == 'hurt':
            return self.hurt
        if kind == 'not':
            return not self.met(c['of'])
        if kind == 'before':
            return self.beat < len(BEATS) and [b['id'] for b in BEATS].index(c['beat']) > self.beat
        since = max(self.last.get(t, -1) for t in c['since'])
        return since >= 0 and not (c['seconds'] and self.now - since >= c['seconds']) and all(self.last.get(t, -1) <= since for t in c['until'])

    def matches(self, triggers, fired):
        kind, tag, required, name = fired
        return any(t['on'] == kind and (tag == t['tag'] if kind == 'event' else (tag + '.').startswith(t['tag'] + '.'))
                   and (kind == 'input' or (set(t['required']) <= set(required) and t['name'] in (None, name))) for t in triggers)

    def poll(self, triggers, owner):
        fired = False
        for i, t in enumerate(triggers):
            if t['on'] != 'condition':
                continue
            w = self.watch.setdefault((owner, i), [None, False])
            if not self.met(t['condition']):
                w[:] = [None, False]
                continue
            w[0] = self.now if w[0] is None else w[0]
            if not w[1] and self.now - w[0] >= t['sustain']:
                w[1] = fired = True
        return fired

    def held(self, e):
        return any(self.met(c) for c in e['hold'])

    def try_open(self, e, forced):
        if self.state[e['id']] != 'dormant':
            return True
        if any(self.state[p] != 'learned' for p in e['after']) or (self.held(e) and not forced):
            return False
        self.waiting.pop(e['id'], None)
        self.state[e['id']] = 'open'
        self.open[e['id']] = dict(step=0, at=self.now + (e['hints'][0]['after'] if e['hints'] else 0), given=0, forced=forced, repeats=0, stuck=-1e9)
        for key in [k for k in self.watch if k[0] in ((e['id'], 'close'), (e['id'], 'stuck'))]:
            del self.watch[key]
        return True

    def opportunity(self, e, from_condition):
        if self.state[e['id']] != 'dormant' or not e['alone'] or self.try_open(e, False):
            return
        if from_condition:
            for key, w in self.watch.items():
                if key[0] == (e['id'], 'when'):
                    w[1] = False
        elif e['lasts'] and self.held(e):
            self.waiting[e['id']] = self.now + e['lasts']

    def learn(self, e):
        if self.state[e['id']] == 'learned' or (e['fresh'] and self.state[e['id']] == 'dormant'):
            return
        given = self.open.pop(e['id'], {}).get('given', 0)
        self.state[e['id']] = 'learned'
        self.note('learned', e['id'] + ('' if given else ' (alone)'))
        if e['ack'] and self.mode != 'off' and (e['ack_always'] or given):
            self.speak(e['ack'])
        self.event('Event.Onboarding.Lesson.Learned', 'Onboarding.Lesson.' + e['id'])

    def close(self, e):
        self.waiting.pop(e['id'], None)
        if self.state[e['id']] == 'open':
            self.state[e['id']] = 'dormant'
            self.open.pop(e['id'])

    def speak(self, text):
        self.last_line = self.now
        self.lines.append((self.now, text))
        self.note('MERIDIAN', text)

    def give(self, e, o, h):
        if self.mode == 'off':
            return True
        if self.held(e) or (self.now < self.quiet and not e['urgent']):
            return False
        if not o['given'] and not o['forced'] and not e['urgent'] and self.last_lesson != e['id'] and self.now - self.last_hint < LESSON_GAP:
            return False
        if h['say'] and self.now - self.last_line < LINE_GAP:
            return False
        o['given'] += 1
        self.last_lesson, self.last_hint = e['id'], self.now
        if h['say']:
            self.speak(h['say'])
        if h['screen'] and self.mode == 'full':
            self.note('screen', h['screen'])
        if h['show']:
            self.note('blinks', ', '.join(h['show']))
        self.player(self, 'hint', e['id'])
        return True

    def handle(self, fired):
        if fired[0] == 'event':
            self.last[fired[1]] = max(self.now, max(self.last.values(), default=0) + 1e-4)
            if fired[1] in QUIET_EVENTS:
                self.quiet = self.now + QUIET
        for e in LESSONS:
            if self.matches(e['proof'], fired):
                self.learn(e)
        for e in LESSONS:
            if self.matches(e['close'], fired):
                self.close(e)
            if self.matches(e['stuck'], fired):
                self.hurry(e)
            if self.matches(e['when'], fired):
                self.opportunity(e, False)
        if 0 <= self.beat < len(BEATS) and self.beat_at is not None and self.matches(BEATS[self.beat]['until'], fired):
            self.beat_done = True
        self.player(self, 'event' if fired[0] == 'event' else 'input', fired[1])

    def hurry(self, e):
        o = self.open.get(e['id'])
        if o and self.now - o['stuck'] >= STUCK_GAP:
            o['stuck'], o['at'] = self.now, min(o['at'], self.now)

    def start_beat(self, index):
        self.beat = index
        if index >= len(BEATS):
            self.note('beat', '(end)')
            return
        b = BEATS[index]
        self.beat_at, self.beat_done = self.now, False
        self.watch = {k: w for k, w in self.watch.items() if k[0] != 'beat'}
        self.beats[b['id']] = [self.now, None, False]
        self.note('beat', b['id'])
        self.player(self, 'beat', b['id'])
        self.act(b['start'])
        for lesson in b['lessons']:
            self.try_open(next(e for e in LESSONS if e['id'] == lesson), True)

    def act(self, actions):
        for a in actions:
            if a['do'] == 'say' and self.mode != 'off':
                self.speak(a['text'])
            elif a['do'] == 'cue':
                self.player(self, 'cue', a['name'])
                self.event('Event.Onboarding.Cue', name=a['name'])
            elif a['do'] == 'call':
                if self.console:
                    self.event('Event.Intercom.Call.Incoming')
                else:
                    self.note(a['name'], '(radio) ' + a['opening'])
                    self.event('Event.Onboarding.Cue', name=a['missed_cue'])

    def tick_beat(self):
        if self.beat >= len(BEATS):
            return
        if self.beat < 0 or self.beat_at is None:
            if self.now >= self.next_beat:
                self.start_beat(self.beat + 1)
            return
        b, elapsed = BEATS[self.beat], self.now - self.beat_at
        gave_up = b['most'] and elapsed >= b['most']
        if not gave_up:
            if elapsed < b['least'] or (b['wait'] and any(self.state[x] != 'learned' for x in b['lessons'])) or (b['until'] and not self.beat_done):
                return
        self.beats[b['id']][1:] = [self.now, bool(gave_up and (b['until'] or b['wait']))]
        self.act(b['end'])
        self.beat_at, self.next_beat = None, self.now + b['then']

    def run(self):
        while self.now < self.length:
            self.now += STEP
            due = [p for p in self.plans if p[0] <= self.now]
            self.plans = [p for p in self.plans if p[0] > self.now]
            for _, _, act in sorted(due, key=lambda p: p[:2]):
                act()
            for e in LESSONS:
                if self.state[e['id']] != 'learned' and self.poll(e['proof'], (e['id'], 'proof')):
                    self.learn(e)
                if self.state[e['id']] == 'open' and self.poll(e['close'], (e['id'], 'close')):
                    self.close(e)
                if self.state[e['id']] == 'dormant' and e['alone'] and self.poll(e['when'], (e['id'], 'when')):
                    self.opportunity(e, True)
                if e['id'] in self.waiting and (self.now >= self.waiting[e['id']] or self.try_open(e, False)):
                    self.waiting.pop(e['id'], None)
            if 0 <= self.beat < len(BEATS) and self.beat_at is not None and self.poll(BEATS[self.beat]['until'], 'beat'):
                self.beat_done = True
            for e in LESSONS:
                o = self.open.get(e['id'])
                if not o or self.now < o['at']:
                    continue
                last = o['step'] >= len(e['hints'])
                if last and (not e['hints'] or not e['repeat'][0] or o['repeats'] >= e['repeat'][1]):
                    continue
                if not self.give(e, o, e['hints'][-1 if last else o['step']]):
                    o['at'] = self.now + 1.0
                    continue
                o['step'], o['repeats'] = o['step'] + (not last), o['repeats'] + last
                o['at'] = self.now + (e['hints'][o['step']]['after'] if o['step'] < len(e['hints']) else e['repeat'][0] or 1e9)
            self.tick_beat()
            while self.queue:
                self.handle(self.queue.pop(0))
        return self


# --- The world and its players ---------------------------------------------------------------------------------

def make_player(helped=3.0, alone=None, leaves=20.0, answers=True, uses_terminal=True, sends_crew=True, repairs=True, trouble=()):
    """helped: seconds to do what a hint says (None: never does). alone: seconds to do it without any hint (None: waits for
    the hint). leaves: seconds between knowing about the mission and going out (None: never goes)."""
    def ask(play, what):
        play.after(helped, what) if helped is not None else None

    def player(play, what, detail):
        do = {'Move': lambda: play.press('Action.Move'),
              'Flashlight': lambda: play.event('Event.Flashlight.On') if play.dark else None,
              'Intercom.Answer': lambda: answer(play), 'Dashboard': lambda: terminal(play),
              'Intercom.Question': lambda: play.event('Event.Intercom.Call.Question'),
              'Dispatch': lambda: send(play), 'Choice': lambda: send(play),
              'Pause': lambda: play.event('Event.PauseMenu.PageShown', name='Main'),
              'Hud': lambda: play.event('Event.PlayerHUD.Checked'), 'Run': lambda: play.press('Action.Sprint'),
              'Creature.Watcher': lambda: play.event('Event.Flashlight.Off')}
        if what == 'hint' and detail in do:
            ask(play, do[detail])
        if what == 'beat' and alone is not None:
            for lesson in next(b for b in BEATS if b['id'] == detail)['lessons']:
                if lesson in do:
                    play.after(alone, do[lesson])
        if what == 'cue' and detail == 'CoupureSalleDeCommandes':
            play.dark = True
            play.after(45, lambda: setattr(play, 'dark', False))
        if what == 'cue' and detail == 'PremiereMission':
            play.after(1, lambda: offer(play))
        if what == 'cue' and detail == 'PremieresOffres':
            play.after(1, lambda: play.event('Event.Dispatch.Offer.Added'))
        if what == 'event' and detail == 'Event.Mission.Started' and leaves is not None:
            play.after(leaves + (15 if helped is not None else 0), lambda: go(play))
        if what == 'event' and detail == 'Event.Intercom.Call.Incoming':
            play.after(36, lambda: None if play.last.get('Event.Intercom.Call.Answered') else play.event('Event.Intercom.Call.Missed'))

    def answer(play):
        if answers and not play.last.get('Event.Intercom.Call.Answered'):
            play.event('Event.Intercom.Call.Answered')
            play.after(28, lambda: play.event('Event.Intercom.Call.Ended'))

    def terminal(play):
        if uses_terminal:
            play.event('Event.Terminal.Opened')

    def send(play):
        if sends_crew and not play.busy:
            play.event('Event.Terminal.Opened')
            play.after(25, lambda: play.event('Event.Dispatch.Mission.Accepted'))

    def offer(play):
        play.event('Event.Mission.Offered')
        play.event('Event.Mission.Started')

    def go(play):
        if play.busy:
            return
        play.busy = True
        play.event('Event.Mission.LeftStartArea')
        for seconds, tag, required in trouble:
            play.after(seconds, lambda tag=tag, required=required: play.event(tag, *required))
        if repairs:
            play.after(240, lambda: play.event('Event.Repair.Started'))
            play.after(262, lambda: play.event('Event.Repair.Done'))
            play.after(262, lambda: play.event('Event.Mission.Returning'))
            play.after(430, lambda: home(play, 'Event.Mission.Succeeded'))
        else:
            play.after(700, lambda: home(play, 'Event.Mission.Failed'))

    def home(play, result):
        play.busy = False
        play.event(result)
        if result == 'Event.Mission.Succeeded':
            play.after(240, lambda: offer(play))        # MissionCampaign: 3 to 5 minutes of rest
        else:
            play.after(120, lambda: offer(play))
    return player


ROAD = ((60, 'Event.Loot.Taken', ()), (110, 'Event.Threat.Seen', ('Creature.Archetype.Lightbound',)), (116, 'Event.Threat.Attack', ('Creature.Archetype.Lightbound',)),
        (121, 'Event.Threat.Frozen', ()), (128, 'Event.Threat.Lost', ('Creature.Archetype.Lightbound',)), (180, 'Event.Weapon.Taken', ()),
        (280, 'Event.Flashlight.BatteryLow', ()), (300, 'Event.Shortcut.Spotted', ()))
PLAYERS = {
    'suit': ("suit les conseils", dict(player=make_player(trouble=ROAD))),
    'sait': ("connaît le genre, n'attend rien", dict(player=make_player(helped=2.0, alone=2.5, leaves=6.0, trouble=ROAD))),
    'perdu': ("ne fait rien du tout", dict(player=make_player(helped=None, leaves=None))),
    'lent': ("hésite 12 s à chaque fois, ne décroche pas", dict(player=make_player(helped=12.0, leaves=90.0, answers=False, trouble=ROAD))),
    'echoue': ("rate la première mission", dict(player=make_player(repairs=False, trouble=ROAD))),
    'sans_interphone': ("niveau sans interphone posé", dict(player=make_player(), console=False)),
    'coupe': ("aide réglée sur Aucune", dict(player=make_player(alone=6.0), mode='off')),
}


def clock(seconds):
    return '-' if seconds is None else '%d:%02d' % divmod(int(seconds), 60)


def play(name):
    return Play(**PLAYERS[name][1]).run()


if __name__ == '__main__':
    wanted = sys.argv[1:] or list(PLAYERS)
    for name in wanted:
        game = play(name)
        print('== %s : %s' % (name, PLAYERS[name][0]))
        if len(sys.argv) > 1:
            for at, kind, text in game.log:
                print('  %6s  %-9s %s' % (clock(at), kind, text))
        else:
            print('  ' + '  '.join('%s %s%s' % (b, clock(at[0]), '*' if at[2] else '') for b, at in game.beats.items()))
            print('  première panne au tableau %s, dehors %s, de retour %s ; %d répliques, au plus %d par tranche de 2 minutes, %d leçons apprises'
                  % (clock(game.last.get('_', next((t for t, k, x in game.log if k == 'beat' and x == 'Tableau'), None))),
                     clock(game.beats.get('Terrain', [None])[0]), clock(game.beats.get('Retour', [None])[0]), len(game.lines),
                     max([sum(t <= u < t + 120 for u, _ in game.lines) for t, _ in game.lines] or [0]), sum(s == 'learned' for s in game.state.values())))
    print('(* : le scénario a cessé d\'attendre)')
