#include "CreatureNestHazardComponent.h"

#include "CreatureNestLibrary.h"
#include "CreatureNestsTags.h"

UCreatureNestHazardComponent::UCreatureNestHazardComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	// Fire and light do not need frame precision.
	PrimaryComponentTick.TickInterval = 0.25f;
	DamageKind = CreatureNestsTags::Damage_Fire;
}

void UCreatureNestHazardComponent::BeginPlay()
{
	Super::BeginPlay();
	SetHazardActive(bStartActive);
}

void UCreatureNestHazardComponent::SetHazardActive(bool bActive)
{
	bHazardActive = bActive;
	ActiveTimeLeft = bActive ? ActiveSeconds : -1.f;
	SetComponentTickEnabled(bActive && DamagePerSecond > 0.f);
}

int32 UCreatureNestHazardComponent::Burst(float Amount, float BurstRadius)
{
	const float UsedRadius = BurstRadius >= 0.f ? BurstRadius : Radius;
	AActor* Owner = GetOwner();
	AActor* Instigator = Owner ? (Owner->GetInstigator() ? static_cast<AActor*>(Owner->GetInstigator()) : Owner) : nullptr;
	return UCreatureNestLibrary::DamageNestsInRadius(this, GetComponentLocation(), UsedRadius, Amount, DamageKind, Instigator, true, bNeedSight);
}

void UCreatureNestHazardComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bHazardActive)
	{
		return;
	}
	AActor* Owner = GetOwner();
	AActor* Instigator = Owner ? (Owner->GetInstigator() ? static_cast<AActor*>(Owner->GetInstigator()) : Owner) : nullptr;
	UCreatureNestLibrary::DamageNestsInRadius(this, GetComponentLocation(), Radius, DamagePerSecond * DeltaTime, DamageKind, Instigator, false, bNeedSight);

	if (ActiveTimeLeft >= 0.f)
	{
		ActiveTimeLeft -= DeltaTime;
		if (ActiveTimeLeft <= 0.f)
		{
			SetHazardActive(false);
		}
	}
}
