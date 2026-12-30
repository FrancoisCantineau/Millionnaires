#include "CrewTalentsCombatBridge.h"

#include "Combat/Damages/DamageStatic.h"
#include "CrewTalentsSubsystem.h"
#include "CrewTalentsTags.h"
#include "Engine/World.h"
#include "FunctionLibrary/HealthLibrary.h"
#include "GameFramework/Actor.h"

bool UCrewTalentsCombatBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCrewTalentsCombatBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// These two are shared by every world (several in the editor): only answer for ours.
	DamageHandle = UDamageStatic::OnModifyDamage.AddWeakLambda(this, [this](const FDamageData& /*DamageData*/, AActor* Target, float& Multiplier)
	{
		if (Target && Target->GetWorld() == GetWorld())
		{
			Multiplier *= UCrewTalentsSubsystem::PawnStat(Target, CrewTalentsTags::Stat_DamageTaken);
		}
	});
	HealthHandle = UHealthLibrary::OnScaleHealthChange.AddWeakLambda(this, [this](AActor* Actor, float Delta, float& Multiplier)
	{
		if (Actor && Actor->GetWorld() == GetWorld())
		{
			Multiplier *= UCrewTalentsSubsystem::PawnStat(Actor, Delta < 0.f ? CrewTalentsTags::Stat_DamageTaken : CrewTalentsTags::Stat_Healing);
		}
	});
}

void UCrewTalentsCombatBridge::Deinitialize()
{
	UDamageStatic::OnModifyDamage.Remove(DamageHandle);
	UHealthLibrary::OnScaleHealthChange.Remove(HealthHandle);
	Super::Deinitialize();
}
