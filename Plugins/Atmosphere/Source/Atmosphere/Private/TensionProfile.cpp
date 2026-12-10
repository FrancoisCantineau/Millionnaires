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
