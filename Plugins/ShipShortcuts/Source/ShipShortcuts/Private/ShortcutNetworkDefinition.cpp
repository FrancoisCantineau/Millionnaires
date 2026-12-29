#include "ShortcutNetworkDefinition.h"

namespace ShortcutNetworkPrivate
{
	/** How a zone was reached. */
	struct FReached
	{
		float Minutes = 0.f;
		FGameplayTag Previous;
		FGameplayTag Shortcut;
		bool bDone = false;
	};
}

const FShortcutDef* UShortcutNetworkDefinition::FindShortcut(const FGameplayTag& Tag) const
{
	return Tag.IsValid() ? Shortcuts.FindByPredicate([&Tag](const FShortcutDef& Def) { return Def.Tag == Tag; }) : nullptr;
}

TArray<FGameplayTag> UShortcutNetworkDefinition::GetZones() const
{
	TArray<FGameplayTag> Zones;
	auto Add = [&Zones](const FGameplayTag& Zone)
	{
		if (Zone.IsValid())
		{
			Zones.AddUnique(Zone);
		}
	};
	Add(HomeZone);
	for (const FShortcutWalk& Walk : Walks)
	{
		Add(Walk.ZoneA);
		Add(Walk.ZoneB);
	}
	for (const FShortcutDef& Def : Shortcuts)
	{
		Add(Def.FromZone);
		Add(Def.ToZone);
	}
	return Zones;
}

FGameplayTag UShortcutNetworkDefinition::FindNode(const FGameplayTag& Zone) const
{
	const TArray<FGameplayTag> Zones = GetZones();
	for (FGameplayTag Current = Zone; Current.IsValid(); Current = Current.RequestDirectParent())
	{
		if (Zones.Contains(Current))
		{
			return Current;
		}
	}
	return FGameplayTag();
}

bool UShortcutNetworkDefinition::FindWay(const FGameplayTag& From, const FGameplayTag& To, const FGameplayTagContainer& Open, bool bForCrew,
	float& OutMinutes, TArray<FGameplayTag>& OutShortcuts) const
{
	OutMinutes = 0.f;
	OutShortcuts.Reset();
	if (!From.IsValid() || !To.IsValid())
	{
		return false;
	}

	using ShortcutNetworkPrivate::FReached;
	TMap<FGameplayTag, FReached> Reached;
	Reached.Add(From);

	// A few dozen zones at most: a plain search for the nearest one is enough.
	while (true)
	{
		FGameplayTag Current;
		float Minutes = TNumericLimits<float>::Max();
		for (const TPair<FGameplayTag, FReached>& Entry : Reached)
		{
			if (!Entry.Value.bDone && Entry.Value.Minutes < Minutes)
			{
				Current = Entry.Key;
				Minutes = Entry.Value.Minutes;
			}
		}
		if (!Current.IsValid())
		{
			return false;
		}
		if (Current == To)
		{
			break;
		}
		Reached[Current].bDone = true;

		auto Step = [&Reached, &Current, Minutes](const FGameplayTag& Next, float Cost, const FGameplayTag& Shortcut)
		{
			if (!Next.IsValid())
			{
				return;
			}
			const float Total = Minutes + FMath::Max(0.f, Cost);
			const FReached* Known = Reached.Find(Next);
			if (!Known || (!Known->bDone && Total < Known->Minutes))
			{
				FReached& Entry = Reached.FindOrAdd(Next);
				Entry.Minutes = Total;
				Entry.Previous = Current;
				Entry.Shortcut = Shortcut;
			}
		};
		for (const FShortcutWalk& Walk : Walks)
		{
			if (Walk.ZoneA == Current)
			{
				Step(Walk.ZoneB, Walk.Minutes, FGameplayTag());
			}
			else if (Walk.ZoneB == Current)
			{
				Step(Walk.ZoneA, Walk.Minutes, FGameplayTag());
			}
		}
		for (const FShortcutDef& Def : Shortcuts)
		{
			if (!Open.HasTagExact(Def.Tag) || (bForCrew && !Def.bCrewUsesIt))
			{
				continue;
			}
			if (Def.FromZone == Current)
			{
				Step(Def.ToZone, Def.Minutes, Def.Tag);
			}
			else if (Def.ToZone == Current && !Def.bOneWay)
			{
				Step(Def.FromZone, Def.Minutes, Def.Tag);
			}
		}
	}

	OutMinutes = Reached[To].Minutes;
	for (FGameplayTag Zone = To; Zone != From; Zone = Reached[Zone].Previous)
	{
		if (Reached[Zone].Shortcut.IsValid())
		{
			OutShortcuts.Insert(Reached[Zone].Shortcut, 0);
		}
	}
	return true;
}
