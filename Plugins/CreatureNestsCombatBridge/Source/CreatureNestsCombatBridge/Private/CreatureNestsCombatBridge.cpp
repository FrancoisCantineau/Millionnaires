#include "CreatureNestsCombatBridge.h"

#include "Combat/Damages/DamageStatic.h"
#include "CreatureNestActor.h"
#include "CreatureNestLibrary.h"
#include "CreatureNestsTags.h"

#include "GameplayEffect.h"

void UCreatureNestsCombatBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Handle = UDamageStatic::OnDamageApplied.AddUObject(this, &UCreatureNestsCombatBridge::HandleDamage);
}

void UCreatureNestsCombatBridge::Deinitialize()
{
	UDamageStatic::OnDamageApplied.Remove(Handle);
	Handle.Reset();
	Super::Deinitialize();
}

float UCreatureNestsCombatBridge::ReadDamage(const FDamageData& DamageData) const
{
	if (DamageData.DamageSpec.IsValid() && DamageData.DamageSpec.Data.IsValid() && !DamageTag.IsNone())
	{
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(DamageTag, /*ErrorIfNotFound*/ false);
		if (Tag.IsValid())
		{
			const float Value = DamageData.DamageSpec.Data->GetSetByCallerMagnitude(Tag, /*WarnIfNotFound*/ false, 0.f);
			if (!FMath::IsNearlyZero(Value))
			{
				return FMath::Abs(Value);
			}
		}
	}
	return FallbackDamage;
}

void UCreatureNestsCombatBridge::HandleDamage(const FDamageData& DamageData, AActor* Target, const FVector& Point, bool bRadial)
{
	// The delegate is static: only the game instance of the world that dealt the damage answers.
	const UWorld* World = DamageData.SourceActor ? DamageData.SourceActor->GetWorld() : (Target ? Target->GetWorld() : nullptr);
	if (!World || World->GetGameInstance() != GetGameInstance())
	{
		return;
	}
	AActor* Instigator = DamageData.SourceActor && DamageData.SourceActor->GetInstigator()
		? static_cast<AActor*>(DamageData.SourceActor->GetInstigator()) : DamageData.SourceActor.Get();

	if (bRadial)
	{
		if (DamageData.Radius > 0.f)
		{
			UCreatureNestLibrary::DamageNestsInRadius(World, Point, DamageData.Radius, ReadDamage(DamageData) * ExplosionMultiplier,
				CreatureNestsTags::Damage_Explosion, Instigator, /*bFalloff*/ true, /*bNeedSight*/ true);
		}
		return;
	}
	ACreatureNestActor* Nest = Cast<ACreatureNestActor>(Target);
	if (!Nest && Target)
	{
		Nest = Cast<ACreatureNestActor>(Target->GetOwner()); // hit a part attached to the nest
	}
	if (Nest)
	{
		Nest->ApplyNestDamage(ReadDamage(DamageData) * ImpactMultiplier, CreatureNestsTags::Damage_Impact, Instigator);
	}
}
