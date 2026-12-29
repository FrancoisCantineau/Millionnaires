"""Vocabulary of lessons.py and scenario.py. Each word returns a plain dict; what it becomes in Unreal is in
onboarding_setup.py, what it does in play is in Docs/Onboarding/README.md."""

L = "Onboarding.Lesson."
A = "Onboarding.Anchor."


# --- Conditions: a state, true or false ---

def between(since, until=(), seconds=0.0):
    """One of `since` happened, none of `until` after it (and less than `seconds` ago, if given)."""
    return {"is": "between", "since": list(since), "until": list(until), "seconds": seconds}


def before(beat):
    """The scenario has not come to this beat yet."""
    return {"is": "before", "beat": beat}


def no(condition):
    return {"is": "not", "of": condition}


DARK = {"is": "dark"}


def hurt(share):
    return {"is": "hurt", "share": share}


MISSION_OVER = ("Event.Mission.Succeeded", "Event.Mission.Failed", "Event.Mission.Aborted")
# On a mission, out of the control room.
AWAY = between(("Event.Mission.LeftStartArea",), MISSION_OVER)
# La Veilleuse is around: the one time when light is a mistake.
WATCHED = between(("Event.Apex.Near",), ("Event.Apex.Left",), 600.0)
LAMP_OFF = no(between(("Event.Flashlight.On",), ("Event.Flashlight.Off", "Event.Flashlight.BatteryEmpty")))


# --- Triggers: something happens ---

def event(tag, *required, name=None):
    return {"on": "event", "tag": tag, "required": list(required), "name": name}


def pressed(tag):
    return {"on": "input", "tag": tag}


def when(condition, sustain=0.0):
    return {"on": "condition", "condition": condition, "sustain": sustain}


def area(name):
    return event("Event.Onboarding.Area.Entered", "Onboarding.Area." + name)


def area_left(name):
    return event("Event.Onboarding.Area.Left", "Onboarding.Area." + name)


# --- Hints ---

IF_STUCK = 3600.0       # a step nobody waits for: only a sign that the player is stuck brings it


def hint(after, say=None, screen=None, key=None, show=(), seconds=0.0):
    """after: seconds since the previous step. screen: {Key} is the key of the input action `key`."""
    return {"after": after, "say": say, "screen": screen, "key": key, "show": list(show), "seconds": seconds}


# --- Actions of a beat ---

def say(text):
    return {"do": "say", "text": text}


def cue(name):
    """Something happens to the ship ([/Script/OnboardingShipBridge...] and [/Script/OnboardingDispatchBridge...])."""
    return {"do": "cue", "name": name}


def call(caller, name, opening, answers, missed_cue):
    return {"do": "call", "caller": caller, "name": name, "opening": opening, "answers": answers, "missed_cue": missed_cue}
