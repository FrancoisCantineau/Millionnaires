#include "TensionProfile.h"

namespace
{
	FTensionEventRule MakeRule(const TCHAR* TagName, float Impulse, float MaxDistance = 0.f, bool bChildren = false)
	{
		FTensionEventRule Rule;
		Rule.EventTag = FGameplayTag::RequestGameplayTag(FName(TagName), /*ErrorIfNotFound*/ false);
		Rule.Impulse = Impulse;
		Rule.MaxDistance = MaxDistance;
		Rule.bIncludeChildTags = bChildren;
		return Rule;
	}
}

UTensionProfile::UTensionProfile()
{
}

TArray<FTensionEventRule> UTensionProfile::MakeDefaultEventRules()
{
	TArray<FTensionEventRule> Rules;
	// Creatures (CreatureAI).
	Rules.Add(MakeRule(TEXT("Event.Threat.Noticed"), 0.45f, 4000.f));
	Rules.Add(MakeRule(TEXT("Event.Threat.Attack"), 0.6f, 3000.f));
	Rules.Add(MakeRule(TEXT("Event.Threat.Hunting"), 0.25f, 5000.f));
	Rules.Add(MakeRule(TEXT("Event.Threat.Reappeared"), 0.55f, 3000.f));
	Rules.Add(MakeRule(TEXT("Event.Threat.Moved"), 0.12f, 2000.f));
	Rules.Add(MakeRule(TEXT("Event.Threat.Frozen"), 0.1f, 2000.f));
	Rules.Add(MakeRule(TEXT("Event.Threat.Seen"), 0.35f, 4000.f));
	Rules.Add(MakeRule(TEXT("Event.Threat.Disturb"), 0.08f, 2000.f));
	Rules.Add(MakeRule(TEXT("Event.Threat.Lost"), -0.1f, 4000.f));
	// The ship (ShipWorld incidents, ShipMission escalation).
	Rules.Add(MakeRule(TEXT("Event.Incident.Triggered"), 0.2f));
	Rules.Add(MakeRule(TEXT("Event.Incident.Escalated"), 0.25f));
	Rules.Add(MakeRule(TEXT("Event.Mission.PressureRaised"), 0.15f));
	// Other ship systems, by name (rules of disabled plugins are dropped below).
	Rules.Add(MakeRule(TEXT("Event.Gravity.Lost"), 0.35f));             // ZeroGravity: the floor lets go
	Rules.Add(MakeRule(TEXT("Event.Gravity.Warning"), 0.1f));           // ZeroGravity: unstable area flickers
	Rules.Add(MakeRule(TEXT("Event.Weather.Strike"), 0.12f));           // PlanetWeather: lightning on the hull
	Rules.Add(MakeRule(TEXT("Event.Weather.Glitch"), 0.08f));           // PlanetWeather: electronics glitch
	Rules.Add(MakeRule(TEXT("Event.Passage.Stuck"), 0.3f, 3000.f));     // Passages: elevator stuck between floors
	Rules.Add(MakeRule(TEXT("Event.Passage.Sealed"), 0.15f, 4000.f));   // Passages: a bulkhead slams shut
	Rules.Add(MakeRule(TEXT("Event.Service.Malfunction"), 0.1f, 2000.f)); // ServiceAutomata: a robot goes wrong
	Rules.Add(MakeRule(TEXT("Event.Sabotage.Committed"), 0.15f));       // Sabotage: someone did this
	Rules.Add(MakeRule(TEXT("Event.Crew.Taken"), 0.3f));                // CrewRescue: a crewmate went silent
<<<<<<< HEAD
	Rules.Add(MakeRule(TEXT("Event.Nest.Discovered"), 0.3f, 3000.f));   // CreatureNests: the player finds a nest
	Rules.Add(MakeRule(TEXT("Event.Nest.CreatureSpawned"), 0.35f, 3000.f)); // CreatureNests: something came out of it
	Rules.Add(MakeRule(TEXT("Event.Nest.Destroyed"), -0.15f, 3000.f));  // CreatureNests: relief, it burns
=======
	Rules.Add(MakeRule(TEXT("Event.Growth.Spread"), 0.12f));           // OrganicGrowth: the growth reached another zone
	Rules.Add(MakeRule(TEXT("Event.Growth.BreachOpened"), 0.3f, 3000.f)); // OrganicGrowth: a panel tears open nearby
	Rules.Add(MakeRule(TEXT("Event.Growth.Regrown"), 0.1f, 2500.f));    // OrganicGrowth: what was cut is back
	Rules.Add(MakeRule(TEXT("Event.Growth.HeartDestroyed"), -0.2f, 4000.f)); // OrganicGrowth: a heart dies, relief
>>>>>>> origin/claude/project-thread-so0kqb
	// The player's own noise.
	Rules.Add(MakeRule(TEXT("Event.Loot.Opened"), 0.03f, 800.f));

	Rules.RemoveAll([](const FTensionEventRule& Rule) { return !Rule.EventTag.IsValid(); });
	return Rules;
}

void UTensionProfile::FillDefaultEventRules()
{
	Modify();
	EventRules = MakeDefaultEventRules();
}
