#include "SabotageCase.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "SabotageCase"

const FSabotageSuspect* USabotageCase::FindSuspect(FName SuspectId) const
{
	return Suspects.FindByPredicate([SuspectId](const FSabotageSuspect& Suspect) { return Suspect.SuspectId == SuspectId; });
}

const FSabotageTraitInfo* USabotageCase::FindTraitInfo(const FGameplayTag& Trait) const
{
	return Traits.FindByPredicate([&Trait](const FSabotageTraitInfo& Info) { return Info.Trait == Trait; });
}

FText USabotageCase::GetTraitLabel(const FGameplayTag& Trait) const
{
	if (const FSabotageTraitInfo* Info = FindTraitInfo(Trait))
	{
		if (!Info->Label.IsEmpty())
		{
			return Info->Label;
		}
	}
	FString Name = Trait.ToString();
	int32 Dot = INDEX_NONE;
	if (Name.FindLastChar(TEXT('.'), Dot))
	{
		Name.RightChopInline(Dot + 1);
	}
	return FText::FromString(Name);
}

FGameplayTagContainer USabotageCase::GetAllTraits() const
{
	FGameplayTagContainer All;
	for (const FSabotageSuspect& Suspect : Suspects)
	{
		All.AppendTags(Suspect.Traits);
	}
	return All;
}

#if WITH_EDITOR
EDataValidationResult USabotageCase::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	for (int32 A = 0; A < Suspects.Num(); ++A)
	{
		if (Suspects[A].SuspectId.IsNone())
		{
			Context.AddError(FText::Format(LOCTEXT("NoId", "Suspect {0} has no SuspectId."), A));
			Result = EDataValidationResult::Invalid;
		}
		for (int32 B = A + 1; B < Suspects.Num(); ++B)
		{
			if (Suspects[A].SuspectId == Suspects[B].SuspectId)
			{
				Context.AddError(FText::Format(LOCTEXT("SameId", "Two suspects share the id {0}."), FText::FromName(Suspects[A].SuspectId)));
				Result = EDataValidationResult::Invalid;
			}
			// Clues only reveal traits the culprit HAS. With A the culprit, B is cleared only if A has
			// a trait B lacks (A's traits are not all in B), and the other way round.
			const bool bBClearable = !Suspects[B].Traits.HasAllExact(Suspects[A].Traits);
			const bool bAClearable = !Suspects[A].Traits.HasAllExact(Suspects[B].Traits);
			if (!bAClearable || !bBClearable)
			{
				Context.AddWarning(FText::Format(LOCTEXT("Indistinct", "{0} and {1}: one has every trait of the other. When the one with fewer traits is the culprit, clues can never clear the other (only an alibi can)."),
					FText::FromName(Suspects[A].SuspectId), FText::FromName(Suspects[B].SuspectId)));
			}
		}
	}
	for (const FGameplayTag& Trait : GetAllTraits())
	{
		const FSabotageTraitInfo* Info = FindTraitInfo(Trait);
		if (!Info || Info->Label.IsEmpty() || Info->ClueTitle.IsEmpty())
		{
			Context.AddWarning(FText::Format(LOCTEXT("NoLabel", "Trait {0} has no board label or clue title."), FText::FromString(Trait.ToString())));
		}
	}
	if (Acts.Num() == 0)
	{
		Context.AddWarning(LOCTEXT("NoActs", "No acts: the culprit never strikes."));
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
