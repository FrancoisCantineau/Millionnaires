#include "DeckMapShipWorldBridge.h"

#include "DeckMapSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "ShipWorldTags.h"

#define LOCTEXT_NAMESPACE "DeckMapShipWorldBridge"

namespace
{
	const FName SourceName(TEXT("ShipWorld"));

	FText DescribeIncident(const FShipIncident& Incident, bool bPower)
	{
		if (bPower)
		{
			return LOCTEXT("PowerCut", "Coupure de courant");
		}
		// Last part of the tag: Incident.Fire -> "Fire". Good enough until incidents carry a name.
		FString Name = Incident.IncidentTag.ToString();
		int32 Dot = INDEX_NONE;
		if (Name.FindLastChar(TEXT('.'), Dot))
		{
			Name.RightChopInline(Dot + 1);
		}
		return FText::Format(LOCTEXT("Incident", "Incident : {0}"), FText::FromString(Name));
	}
}

bool UDeckMapShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UDeckMapShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UGameInstance* GI = InWorld.GetGameInstance();
	if (UIncidentManager* IM = GI ? GI->GetSubsystem<UIncidentManager>() : nullptr)
	{
		IM->OnIncidentTriggered.AddDynamic(this, &UDeckMapShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.AddDynamic(this, &UDeckMapShipWorldBridge::HandleIncidentChanged);
		BoundIncidentManager = IM;
	}
	// Incidents restored from a save or started before this world.
	RefreshZoneStates();
}

void UDeckMapShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* IM = BoundIncidentManager.Get())
	{
		IM->OnIncidentTriggered.RemoveDynamic(this, &UDeckMapShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.RemoveDynamic(this, &UDeckMapShipWorldBridge::HandleIncidentChanged);
	}
	BoundIncidentManager.Reset();
	Super::Deinitialize();
}

void UDeckMapShipWorldBridge::HandleIncidentChanged(FShipIncident Incident)
{
	RefreshZoneStates();
}

void UDeckMapShipWorldBridge::RefreshZoneStates()
{
	UDeckMapSubsystem* Maps = GetWorld() ? GetWorld()->GetSubsystem<UDeckMapSubsystem>() : nullptr;
	const UIncidentManager* IM = BoundIncidentManager.Get();
	if (!Maps)
	{
		return;
	}
	Maps->ClearZoneStates(SourceName);
	if (!IM)
	{
		return;
	}

	TMap<FGameplayTag, FDeckMapZoneState> States;
	for (const FShipIncident& Incident : IM->GetActiveIncidents())
	{
		if (Incident.bIsResolved || !Incident.AffectedZone.IsValid())
		{
			continue; // ship-wide incidents have no place on a map
		}
		const bool bPower = Incident.IncidentTag.MatchesTag(ShipWorldTags::Incident_Power)
			|| Incident.AffectedSystems.HasTag(ShipWorldTags::Incident_AffectsSystem_Power)
			|| Incident.AffectedSystems.HasTag(ShipWorldTags::Incident_AffectsSystem_Light);

		FDeckMapZoneState& State = States.FindOrAdd(Incident.AffectedZone);
		State.bPowerOff |= bPower;
		State.bAlert |= !bPower;
		const FText Note = DescribeIncident(Incident, bPower);
		if (!State.Notes.ContainsByPredicate([&Note](const FText& T) { return T.EqualTo(Note); }))
		{
			State.Notes.Add(Note);
		}
	}

	for (const TPair<FGameplayTag, FDeckMapZoneState>& Pair : States)
	{
		Maps->SetZoneState(SourceName, Pair.Key, Pair.Value);
	}
}

#undef LOCTEXT_NAMESPACE
