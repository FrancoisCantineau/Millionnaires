#include "ApexCreatureDeckMapBridge.h"

#include "ApexCreatureSubsystem.h"
#include "DeckMapSubsystem.h"
#include "DeckMapTypes.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "ApexCreatureDeckMapBridge"

namespace ApexCreatureDeckMapBridgePrivate
{
	const FName Source(TEXT("ApexCreature"));
}

void UApexCreatureDeckMapBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UApexCreatureSubsystem* Subsystem = Collection.InitializeDependency<UApexCreatureSubsystem>();
	Super::Initialize(Collection);
	Apex = Subsystem;
	if (Subsystem)
	{
		MovedHandle = Subsystem->OnMovedNative.AddUObject(this, &UApexCreatureDeckMapBridge::HandleMoved);
		PhaseHandle = Subsystem->OnPhaseChangedNative.AddUObject(this, &UApexCreatureDeckMapBridge::HandlePhase);
	}
}

void UApexCreatureDeckMapBridge::Deinitialize()
{
	if (UApexCreatureSubsystem* Subsystem = Apex.Get())
	{
		Subsystem->OnMovedNative.Remove(MovedHandle);
		Subsystem->OnPhaseChangedNative.Remove(PhaseHandle);
	}
	Apex.Reset();
	Super::Deinitialize();
}

void UApexCreatureDeckMapBridge::HandleMoved(const FGameplayTag& From, const FGameplayTag& To, FName LinkSource)
{
	Refresh();
}

void UApexCreatureDeckMapBridge::HandlePhase(EApexPhase OldPhase, EApexPhase NewPhase)
{
	Refresh();
}

void UApexCreatureDeckMapBridge::Refresh()
{
	const UApexCreatureSubsystem* Subsystem = Apex.Get();
	UDeckMapSubsystem* Map = UDeckMapSubsystem::Get(this);
	if (!Subsystem || !Map || Subsystem->GetZone() == Shown)
	{
		return;
	}
	if (Shown.IsValid())
	{
		Map->ClearZoneState(ApexCreatureDeckMapBridgePrivate::Source, Shown);
	}
	Shown = Subsystem->GetZone();
	if (Shown.IsValid())
	{
		FDeckMapZoneState State;
		State.Danger01 = FMath::Clamp(Danger, 0.f, 1.f);
		State.Notes.Add(GameText::Get(TEXT("ApexCreatureDeckMap.Surge"), LOCTEXT("Surge", "Unexplained power surge")));
		Map->SetZoneState(ApexCreatureDeckMapBridgePrivate::Source, Shown, State);
	}
}

#undef LOCTEXT_NAMESPACE
