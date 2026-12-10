#include "PassagesShipWorldBridge.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Modules/ModuleManager.h"
#include "PassageBase.h"
#include "PassageSubsystem.h"
#include "ShipWorldTags.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, PassagesShipWorldBridge)

namespace PassagesShipWorldTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_AffectsSystem_Bulkhead, "Incident.AffectsSystem.Bulkhead", "The incident seals the bulkheads of its zone (Passages).");
}

bool UPassagesShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPassagesShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UGameInstance* GI = InWorld.GetGameInstance();
	if (UIncidentManager* IM = GI ? GI->GetSubsystem<UIncidentManager>() : nullptr)
	{
		IM->OnIncidentTriggered.AddDynamic(this, &UPassagesShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.AddDynamic(this, &UPassagesShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentEscalated.AddDynamic(this, &UPassagesShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentsRestored.AddDynamic(this, &UPassagesShipWorldBridge::HandleIncidentsRestored);
		BoundIncidentManager = IM;
	}
	if (UPassageSubsystem* Passages = GI ? GI->GetSubsystem<UPassageSubsystem>() : nullptr)
	{
		// Actors begin play after this: they are picked up as they register.
		Passages->OnPassagesListChanged.AddDynamic(this, &UPassagesShipWorldBridge::HandlePassagesListChanged);
		BoundPassages = Passages;
	}
	Refresh();
}

void UPassagesShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* IM = BoundIncidentManager.Get())
	{
		IM->OnIncidentTriggered.RemoveDynamic(this, &UPassagesShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.RemoveDynamic(this, &UPassagesShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentEscalated.RemoveDynamic(this, &UPassagesShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentsRestored.RemoveDynamic(this, &UPassagesShipWorldBridge::HandleIncidentsRestored);
	}
	if (UPassageSubsystem* Passages = BoundPassages.Get())
	{
		Passages->OnPassagesListChanged.RemoveDynamic(this, &UPassagesShipWorldBridge::HandlePassagesListChanged);
		// Seal orders live in the game instance: withdraw ours when this world goes.
		for (const FGameplayTag& Reason : GivenReasons)
		{
			Passages->SetSealsForReason(Reason, TArray<FPassageSeal>());
		}
	}
	GivenReasons.Reset();
	BoundIncidentManager.Reset();
	BoundPassages.Reset();
	Super::Deinitialize();
}

void UPassagesShipWorldBridge::HandleIncidentChanged(FShipIncident Incident)
{
	Refresh();
}

void UPassagesShipWorldBridge::HandleIncidentsRestored()
{
	Refresh();
}

void UPassagesShipWorldBridge::HandlePassagesListChanged()
{
	Refresh();
}

bool UPassagesShipWorldBridge::DoesIncidentSeal(const FShipIncident& Incident) const
{
	const UPassagesShipWorldSettings* Settings = GetDefault<UPassagesShipWorldSettings>();
	if (Incident.IncidentTag.IsValid() && Incident.IncidentTag.MatchesAny(Settings->SealingIncidents))
	{
		return true;
	}
	if (Incident.AffectedSystems.HasTag(PassagesShipWorldTags::Incident_AffectsSystem_Bulkhead))
	{
		return true;
	}
	return Settings->bSealOnCriticalIncidents && Incident.Severity == EShipIncidentSeverity::Critical;
}

void UPassagesShipWorldBridge::Refresh()
{
	UPassageSubsystem* Passages = BoundPassages.Get();
	const UIncidentManager* IM = BoundIncidentManager.Get();
	if (!Passages)
	{
		return;
	}

	// Power.
	for (APassageBase* Passage : Passages->GetPassages())
	{
		if (Passage->bNeedsPower)
		{
			const bool bCut = IM && IM->IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Power, Passage->Zone, Passage->Floor);
			Passage->SetPowered(!bCut);
		}
	}

	// Seals, grouped by reason (the incident type).
	TMap<FGameplayTag, TArray<FPassageSeal>> SealsByReason;
	if (IM)
	{
		for (const FShipIncident& Incident : IM->GetActiveIncidents())
		{
			if (Incident.bIsResolved || !DoesIncidentSeal(Incident))
			{
				continue;
			}
			const FGameplayTag Reason = Incident.IncidentTag.IsValid() ? Incident.IncidentTag : PassagesShipWorldTags::Incident_AffectsSystem_Bulkhead.GetTag();
			FPassageSeal Seal;
			Seal.Zone = Incident.AffectedZone;
			Seal.Floor = Incident.AffectedFloor;
			Seal.Reason = Reason;
			SealsByReason.FindOrAdd(Reason).AddUnique(Seal);
		}
	}

	for (const FGameplayTag& OldReason : GivenReasons)
	{
		if (!SealsByReason.Contains(OldReason))
		{
			Passages->SetSealsForReason(OldReason, TArray<FPassageSeal>());
		}
	}
	GivenReasons.Reset();
	for (const TPair<FGameplayTag, TArray<FPassageSeal>>& Pair : SealsByReason)
	{
		Passages->SetSealsForReason(Pair.Key, Pair.Value);
		GivenReasons.Add(Pair.Key);
	}
}
