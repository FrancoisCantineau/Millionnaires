#include "ZoneDefinition.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "ZoneDefinition"

const UZoneFragment* UZoneDefinition::FindFragmentByClass(TSubclassOf<UZoneFragment> FragmentClass) const
{
	if (!FragmentClass)
	{
		return nullptr;
	}
	for (const UZoneFragment* Fragment : Fragments)
	{
		if (Fragment && Fragment->IsA(FragmentClass))
		{
			return Fragment;
		}
	}
	return nullptr;
}

FText UZoneDefinition::GetDisplayNameOrTag() const
{
	if (!DisplayName.IsEmpty())
	{
		return DisplayName;
	}
	FString Name = ZoneTag.ToString();
	int32 Dot = INDEX_NONE;
	if (Name.FindLastChar(TEXT('.'), Dot))
	{
		Name.RightChopInline(Dot + 1);
	}
	return FText::FromString(Name.IsEmpty() ? GetName() : Name);
}

FPrimaryAssetId UZoneDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("ZoneDefinition"), GetFName());
}

#if WITH_EDITOR
EDataValidationResult UZoneDefinition::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	if (!ZoneTag.IsValid())
	{
		Context.AddError(LOCTEXT("NoTag", "Zone Tag is empty: the zone cannot be found."));
		Result = EDataValidationResult::Invalid;
	}

	TSet<FGameplayTag> Seen;
	for (const FZoneResourceStock& Stock : Resources)
	{
		if (!Stock.Resource.IsValid())
		{
			Context.AddError(LOCTEXT("NoResource", "A resource line has no Resource tag."));
			Result = EDataValidationResult::Invalid;
		}
		else if (Seen.Contains(Stock.Resource))
		{
			Context.AddError(FText::Format(LOCTEXT("DupResource", "Resource {0} is listed twice."), FText::FromName(Stock.Resource.GetTagName())));
			Result = EDataValidationResult::Invalid;
		}
		Seen.Add(Stock.Resource);
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
