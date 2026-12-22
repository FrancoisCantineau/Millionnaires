#include "ApexCreatureNestsBridge.h"

#include "ApexCreatureSubsystem.h"
#include "CreatureNestSubsystem.h"
#include "CreatureNestsTags.h"

namespace ApexCreatureNestsBridgePrivate
{
	const FName Source(TEXT("ApexCreature"));
}

void UApexCreatureNestsBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UApexCreatureSubsystem* Subsystem = Collection.InitializeDependency<UApexCreatureSubsystem>();
	UCreatureNestSubsystem* NestSubsystem = Collection.InitializeDependency<UCreatureNestSubsystem>();
	Super::Initialize(Collection);
	Apex = Subsystem;
	Nests = NestSubsystem;
	if (Subsystem)
	{
		MovedHandle = Subsystem->OnMovedNative.AddUObject(this, &UApexCreatureNestsBridge::HandleMoved);
		PhaseHandle = Subsystem->OnPhaseChangedNative.AddUObject(this, &UApexCreatureNestsBridge::HandlePhase);
	}
}

void UApexCreatureNestsBridge::Deinitialize()
{
	if (UApexCreatureSubsystem* Subsystem = Apex.Get())
	{
		Subsystem->OnMovedNative.Remove(MovedHandle);
		Subsystem->OnPhaseChangedNative.Remove(PhaseHandle);
	}
	if (UCreatureNestSubsystem* NestSubsystem = Nests.Get(); NestSubsystem && Slowed.IsValid())
	{
		NestSubsystem->SetZoneGrowthModifier(Slowed, ApexCreatureNestsBridgePrivate::Source, 1.f);
	}
	Slowed = FGameplayTag();
	Apex.Reset();
	Nests.Reset();
	Super::Deinitialize();
}

void UApexCreatureNestsBridge::HandleMoved(const FGameplayTag& From, const FGameplayTag& To, FName LinkSource)
{
	Refresh(/*bBurn*/ true);
}

void UApexCreatureNestsBridge::HandlePhase(EApexPhase OldPhase, EApexPhase NewPhase)
{
	// Waking up or a restored save: the zone is new here, but it did not just walk in.
	Refresh(/*bBurn*/ false);
}

void UApexCreatureNestsBridge::Refresh(bool bBurn)
{
	const UApexCreatureSubsystem* Subsystem = Apex.Get();
	UCreatureNestSubsystem* NestSubsystem = Nests.Get();
	if (!Subsystem || !NestSubsystem || Subsystem->GetZone() == Slowed)
	{
		return;
	}
	if (Slowed.IsValid())
	{
		NestSubsystem->SetZoneGrowthModifier(Slowed, ApexCreatureNestsBridgePrivate::Source, 1.f);
	}
	Slowed = Subsystem->GetZone();
	if (Slowed.IsValid())
	{
		NestSubsystem->SetZoneGrowthModifier(Slowed, ApexCreatureNestsBridgePrivate::Source, GrowthMultiplier);
		if (bBurn && ArrivalDamage > 0.f)
		{
			NestSubsystem->DamageNestsInZone(Slowed, ArrivalDamage, CreatureNestsTags::Damage_Light);
		}
	}
}
