#include "ApexCreatureZoneBridge.h"

#include "ApexCreatureSubsystem.h"
#include "ZoneDefinition.h"
#include "ZoneResourceSubsystem.h"

namespace ApexCreatureZoneBridgePrivate
{
	const FName Source(TEXT("ApexCreature"));
	/** Volumes are drawn on purpose: they win over guesses (nearest lamp). */
	constexpr int32 ResolverPriority = 100;
}

void UApexCreatureZoneBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UApexCreatureSubsystem* Subsystem = Collection.InitializeDependency<UApexCreatureSubsystem>();
	UZoneResourceSubsystem* ZoneSubsystem = Collection.InitializeDependency<UZoneResourceSubsystem>();
	Super::Initialize(Collection);
	Apex = Subsystem;
	Zones = ZoneSubsystem;
	if (!Subsystem || !ZoneSubsystem)
	{
		return;
	}
	MovedHandle = Subsystem->OnMovedNative.AddUObject(this, &UApexCreatureZoneBridge::HandleMoved);
	PhaseHandle = Subsystem->OnPhaseChangedNative.AddUObject(this, &UApexCreatureZoneBridge::HandlePhase);

	TWeakObjectPtr<UZoneResourceSubsystem> WeakZones = ZoneSubsystem;
	Subsystem->AddZoneResolver(ApexCreatureZoneBridgePrivate::Source, ApexCreatureZoneBridgePrivate::ResolverPriority,
		[WeakZones](const FVector& Location)
		{
			const UZoneResourceSubsystem* Known = WeakZones.Get();
			return Known ? Known->FindZoneAtLocation(Location) : FGameplayTag();
		});
	Subsystem->AddZoneNameResolver(ApexCreatureZoneBridgePrivate::Source, ApexCreatureZoneBridgePrivate::ResolverPriority,
		[WeakZones](const FGameplayTag& Zone)
		{
			const UZoneResourceSubsystem* Known = WeakZones.Get();
			const UZoneDefinition* Definition = Known ? Known->GetZoneDefinition(Zone) : nullptr;
			return Definition ? Definition->DisplayName : FText::GetEmpty();
		});
}

void UApexCreatureZoneBridge::Deinitialize()
{
	if (UApexCreatureSubsystem* Subsystem = Apex.Get())
	{
		Subsystem->OnMovedNative.Remove(MovedHandle);
		Subsystem->OnPhaseChangedNative.Remove(PhaseHandle);
		Subsystem->AddZoneResolver(ApexCreatureZoneBridgePrivate::Source, ApexCreatureZoneBridgePrivate::ResolverPriority, nullptr);
		Subsystem->AddZoneNameResolver(ApexCreatureZoneBridgePrivate::Source, ApexCreatureZoneBridgePrivate::ResolverPriority, nullptr);
	}
	if (UZoneResourceSubsystem* ZoneSubsystem = Zones.Get())
	{
		ZoneSubsystem->ClearDangerModifiersFromSource(ApexCreatureZoneBridgePrivate::Source);
	}
	Apex.Reset();
	Zones.Reset();
	Super::Deinitialize();
}

void UApexCreatureZoneBridge::HandleMoved(const FGameplayTag& From, const FGameplayTag& To, FName LinkSource)
{
	Refresh();
}

void UApexCreatureZoneBridge::HandlePhase(EApexPhase OldPhase, EApexPhase NewPhase)
{
	Refresh();
}

void UApexCreatureZoneBridge::Refresh()
{
	const UApexCreatureSubsystem* Subsystem = Apex.Get();
	UZoneResourceSubsystem* ZoneSubsystem = Zones.Get();
	if (!Subsystem || !ZoneSubsystem || Subsystem->GetZone() == Shown)
	{
		return;
	}
	if (Shown.IsValid())
	{
		ZoneSubsystem->SetDangerModifier(Shown, ApexCreatureZoneBridgePrivate::Source, 0.f);
	}
	Shown = Subsystem->GetZone();
	if (Shown.IsValid())
	{
		ZoneSubsystem->SetDangerModifier(Shown, ApexCreatureZoneBridgePrivate::Source, Danger);
	}
}
