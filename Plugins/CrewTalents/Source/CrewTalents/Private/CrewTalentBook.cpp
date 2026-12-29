#include "CrewTalentBook.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

const FCrewTalent* UCrewTalentBook::FindTalent(FName Id) const
{
	return Talents.FindByPredicate([Id](const FCrewTalent& Talent) { return Talent.Id == Id; });
}

#if WITH_EDITOR
EDataValidationResult UCrewTalentBook::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	for (const FCrewMemberTalents& Member : Members)
	{
		for (const FName& Id : Member.Talents)
		{
			if (!FindTalent(Id))
			{
				Context.AddError(FText::FromString(FString::Printf(TEXT("%s has an unknown talent: %s"), *Member.MemberId.ToString(), *Id.ToString())));
				Result = EDataValidationResult::Invalid;
			}
		}
	}
	return Result;
}
#endif
