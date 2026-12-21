#include "OrganicGrowthLibrary.h"

#include "GrowthStageComponent.h"
#include "OrganicGrowthSubsystem.h"

#include "GameFramework/Actor.h"

float UOrganicGrowthLibrary::ApplyGrowthDamage(AActor* Target, float Damage, FGameplayTag Kind, AActor* DamageInstigator)
{
	if (!Target)
	{
		return 0.f;
	}
	TArray<UGrowthStageComponent*> GrowthComponents;
	Target->GetComponents<UGrowthStageComponent>(GrowthComponents);
	float Taken = 0.f;
	for (UGrowthStageComponent* Growth : GrowthComponents)
	{
		Taken += Growth->ApplyGrowthDamage(Damage, Kind, DamageInstigator);
	}
	return Taken;
}

bool UOrganicGrowthLibrary::IsGrowth(const AActor* Target)
{
	if (!Target)
	{
		return false;
	}
	TArray<UGrowthStageComponent*> GrowthComponents;
	Target->GetComponents<UGrowthStageComponent>(GrowthComponents);
	for (const UGrowthStageComponent* Growth : GrowthComponents)
	{
		if (Growth->IsGrown())
		{
			return true;
		}
	}
	return false;
}

float UOrganicGrowthLibrary::GetGrowthLevel(const UObject* WorldContextObject, FGameplayTag Zone)
{
	const UOrganicGrowthSubsystem* Growth = UOrganicGrowthSubsystem::Get(WorldContextObject);
	return Growth ? Growth->GetLevel(Zone) : 0.f;
}

EGrowthStage UOrganicGrowthLibrary::GetGrowthStage(const UObject* WorldContextObject, FGameplayTag Zone)
{
	const UOrganicGrowthSubsystem* Growth = UOrganicGrowthSubsystem::Get(WorldContextObject);
	return Growth ? Growth->GetStage(Zone) : EGrowthStage::None;
}
