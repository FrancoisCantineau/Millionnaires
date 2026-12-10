#include "UpgradeDefinition.h"

bool UUpgradeDefinition::AppliesTo(const UObject* Subject) const
{
	if (Subjects.IsEmpty())
	{
		return true;
	}
	if (!Subject)
	{
		return false;
	}
	const FSoftObjectPath SubjectPath(Subject);
	for (const TSoftObjectPtr<UObject>& Entry : Subjects)
	{
		if (Entry.ToSoftObjectPath() == SubjectPath)
		{
			return true;
		}
	}
	return false;
}

FPrimaryAssetId UUpgradeDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("UpgradeDefinition"), GetFName());
}

FPrimaryAssetId UCraftRecipe::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("CraftRecipe"), GetFName());
}
