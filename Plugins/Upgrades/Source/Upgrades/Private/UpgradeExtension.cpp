#include "UpgradeExtension.h"

#include "UpgradeSubsystem.h"

void UUpgradeExtension::InitializeExtension(UUpgradeSubsystem* InSubsystem)
{
	Subsystem = InSubsystem;
}

void UUpgradeExtension::DeinitializeExtension()
{
	Baselines.Reset();
}

UUpgradeSubsystem* UUpgradeExtension::GetSubsystem() const
{
	return Subsystem.Get();
}

float UUpgradeExtension::GetStat(FGameplayTag Stat, float Base, const UObject* Subject) const
{
	const UUpgradeSubsystem* Upgrades = Subsystem.Get();
	return Upgrades ? Upgrades->GetStatValue(Stat, Base, Subject) : Base;
}

float UUpgradeExtension::GetBaseline(const UObject* Target, FName Key, float CurrentValue)
{
	if (!Target)
	{
		return CurrentValue;
	}
	TMap<FName, float>& Values = Baselines.FindOrAdd(FObjectKey(Target));
	if (const float* Found = Values.Find(Key))
	{
		return *Found;
	}
	Values.Add(Key, CurrentValue);
	return CurrentValue;
}

void UUpgradeExtension::PruneBaselines()
{
	for (auto It = Baselines.CreateIterator(); It; ++It)
	{
		if (!It.Key().ResolveObjectPtr())
		{
			It.RemoveCurrent();
		}
	}
}
