#include "PacingSettings.h"

namespace PacingSettingsPrivate
{
	FPacingKindRule MakeKind(const TCHAR* Kind, float Load, bool bInCalm, bool bInCrest, float MinGap, float MaxWait)
	{
		FPacingKindRule Rule;
		Rule.Kind = Kind;
		Rule.Load = Load;
		Rule.bInCalm = bInCalm;
		Rule.bInCrest = bInCrest;
		Rule.MinGapSeconds = MinGap;
		Rule.MaxWaitSeconds = MaxWait;
		return Rule;
	}

	FPacingEventRule MakeEvent(const TCHAR* Event, const TCHAR* Kind, float MaxDistance = 0.f)
	{
		FPacingEventRule Rule;
		Rule.Event = Event;
		Rule.Kind = Kind;
		Rule.MaxDistance = MaxDistance;
		return Rule;
	}
}

UPacingSettings::UPacingSettings()
{
	using namespace PacingSettingsPrivate;

	// Tools/Pacing/run_pacing.py reads these lines: one call per line.
	// Kind, load, in calm, in crest, gap, longest wait.
	Kinds.Add(MakeKind(TEXT("Problem"), 0.30f, false, false, 60.f, 240.f));
	Kinds.Add(MakeKind(TEXT("Reveal"), 0.30f, false, false, 0.f, 0.f));
	Kinds.Add(MakeKind(TEXT("Spawn"), 0.35f, false, false, 45.f, 180.f));
	Kinds.Add(MakeKind(TEXT("Apex"), 0.60f, false, false, 0.f, 240.f));
	Kinds.Add(MakeKind(TEXT("Call"), 0.10f, true, false, 20.f, 120.f));
	Kinds.Add(MakeKind(TEXT("Omen"), 0.08f, false, false, 15.f, 0.f));
	Kinds.Add(MakeKind(TEXT("Life"), 0.05f, true, false, 15.f, 0.f));
	// Never asked for: only what the events below weigh.
	Kinds.Add(MakeKind(TEXT("Shock"), 0.40f, true, true, 0.f, 0.f));
	Kinds.Add(MakeKind(TEXT("Setback"), 0.20f, true, true, 0.f, 0.f));

	Events.Add(MakeEvent(TEXT("Event.Incident.Triggered"), TEXT("Problem")));
	Events.Add(MakeEvent(TEXT("Event.Incident.Escalated"), TEXT("Setback")));
	Events.Add(MakeEvent(TEXT("Event.Campaign.Lost"), TEXT("Setback")));
	Events.Add(MakeEvent(TEXT("Event.Crew.Taken"), TEXT("Setback")));
	Events.Add(MakeEvent(TEXT("Event.Nest.Discovered"), TEXT("Setback"), 3000.f));
	Events.Add(MakeEvent(TEXT("Event.Nest.CreatureSpawned"), TEXT("Spawn"), 3000.f));
	Events.Add(MakeEvent(TEXT("Event.Apex.Manifested"), TEXT("Apex")));
	Events.Add(MakeEvent(TEXT("Event.Threat.Noticed"), TEXT("Shock"), 4000.f));
	Events.Add(MakeEvent(TEXT("Event.Threat.Attack"), TEXT("Shock"), 3000.f));
	Events.Add(MakeEvent(TEXT("Event.Gravity.Lost"), TEXT("Setback")));
	Events.Add(MakeEvent(TEXT("Event.Passage.Stuck"), TEXT("Shock"), 3000.f));
	Events.Add(MakeEvent(TEXT("Event.Growth.BreachOpened"), TEXT("Setback"), 3000.f));

	ReliefEvents = { TEXT("Event.Mission.Succeeded"), TEXT("Event.Repair.Done"), TEXT("Event.Nest.Destroyed"), TEXT("Event.Growth.HeartDestroyed"), TEXT("Event.Crew.Recruited") };
	SetbackEvents = { TEXT("Event.Player.KnockedOut"), TEXT("Event.Crew.Relay") };
}
