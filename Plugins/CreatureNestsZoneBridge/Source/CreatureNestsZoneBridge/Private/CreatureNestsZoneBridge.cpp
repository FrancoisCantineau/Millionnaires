#include "CreatureNestsZoneBridge.h"

#include "CreatureNestSubsystem.h"
#include "ZoneDefinition.h"
#include "ZoneResourceSubsystem.h"
#include "Time/GameClockSubsystem.h"

#include "Engine/GameInstance.h"

namespace CreatureNestsZoneBridgePrivate
{
	const FName DangerSource(TEXT("CreatureNests"));
}

void UCreatureNestsZoneBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UCreatureNestSubsystem* Nests = Collection.InitializeDependency<UCreatureNestSubsystem>();
	UZoneResourceSubsystem* Zones = Collection.InitializeDependency<UZoneResourceSubsystem>();
	UGameClockSubsystem* Clock = Collection.InitializeDependency<UGameClockSubsystem>();
	Super::Initialize(Collection);

	BoundNests = Nests;
	BoundZones = Zones;
	if (Nests)
	{
		NestHandle = Nests->OnNestChangedNative.AddUObject(this, &UCreatureNestsZoneBridge::HandleNestChanged);
		RestoredHandle = Nests->OnNestsRestoredNative.AddUObject(this, &UCreatureNestsZoneBridge::RefreshDanger);
		TWeakObjectPtr<UZoneResourceSubsystem> WeakZones = Zones;
		Nests->SetZoneResolver([WeakZones](const FVector& Location)
		{
			const UZoneResourceSubsystem* ZoneSubsystem = WeakZones.Get();
			return ZoneSubsystem ? ZoneSubsystem->FindZoneAtLocation(Location) : FGameplayTag();
		});
		Nests->SetZoneNameResolver([WeakZones](const FGameplayTag& Zone)
		{
			const UZoneResourceSubsystem* ZoneSubsystem = WeakZones.Get();
			const UZoneDefinition* Definition = ZoneSubsystem ? ZoneSubsystem->GetZoneDefinition(Zone) : nullptr;
			return Definition ? Definition->DisplayName : FText::GetEmpty();
		});
	}
	if (Clock)
	{
		Clock->OnHourChanged.AddDynamic(this, &UCreatureNestsZoneBridge::HandleHourChanged);
		bClockBound = true;
	}
}

void UCreatureNestsZoneBridge::Deinitialize()
{
	if (UCreatureNestSubsystem* Nests = BoundNests.Get())
	{
		Nests->OnNestChangedNative.Remove(NestHandle);
		Nests->OnNestsRestoredNative.Remove(RestoredHandle);
		Nests->SetZoneResolver(nullptr);
		Nests->SetZoneNameResolver(nullptr);
	}
	if (bClockBound)
	{
		if (UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr)
		{
			Clock->OnHourChanged.RemoveDynamic(this, &UCreatureNestsZoneBridge::HandleHourChanged);
		}
		bClockBound = false;
	}
	if (UZoneResourceSubsystem* Zones = BoundZones.Get())
	{
		Zones->ClearDangerModifiersFromSource(CreatureNestsZoneBridgePrivate::DangerSource);
	}
	BoundNests.Reset();
	BoundZones.Reset();
	DangerZones.Reset();
	Super::Deinitialize();
}

void UCreatureNestsZoneBridge::HandleNestChanged(const FCreatureNestState& Nest, const FGameplayTag& EventTag)
{
	// Any change (seeded, grew, destroyed, discovered) may move a zone's pressure.
	RefreshDanger();
}

void UCreatureNestsZoneBridge::RefreshDanger()
{
	const UCreatureNestSubsystem* Nests = BoundNests.Get();
	UZoneResourceSubsystem* Zones = BoundZones.Get();
	if (!Nests || !Zones)
	{
		return;
	}
	TSet<FGameplayTag> Now;
	for (const TPair<FGameplayTag, float>& Pair : Nests->GetInfestedZones(bDangerFromKnownNestsOnly))
	{
		const float Danger = FMath::Min(MaxDanger, Pair.Value * DangerPerPressure);
		Zones->SetDangerModifier(Pair.Key, CreatureNestsZoneBridgePrivate::DangerSource, Danger);
		Now.Add(Pair.Key);
	}
	for (const FGameplayTag& Zone : DangerZones)
	{
		if (!Now.Contains(Zone))
		{
			Zones->SetDangerModifier(Zone, CreatureNestsZoneBridgePrivate::DangerSource, 0.f);
		}
	}
	DangerZones = MoveTemp(Now);
}

void UCreatureNestsZoneBridge::HandleHourChanged(int32 NewHour, int32 Day)
{
	const UCreatureNestSubsystem* Nests = BoundNests.Get();
	UZoneResourceSubsystem* Zones = BoundZones.Get();
	if (!Nests || !Zones || DrainRules.Num() == 0)
	{
		return;
	}
	for (const TPair<FGameplayTag, float>& Pair : Nests->GetInfestedZones(false))
	{
		for (const FCreatureNestDrainRule& Rule : DrainRules)
		{
			const float Amount = Rule.PerPressurePerDay * Pair.Value / 24.f;
			if (Rule.Resource.IsValid() && Amount > 0.f)
			{
				Zones->TakeResource(Pair.Key, Rule.Resource, Amount, /*bIncludeChildZones*/ true);
			}
		}
	}
	// Danger also follows growth without an event (pressure changes only at stage changes, but a
	// load may have restored nests silently).
	RefreshDanger();
}
