#include "SabotageShipWorldBridge.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Event/GameplayEventBus.h"
#include "Map/Events/IncidentDefinition.h"
#include "Map/Events/IncidentManager.h"
#include "SabotageCase.h"
#include "SabotageSubsystem.h"
#include "SabotageTags.h"
#include "ShipWorldTags.h"
#include "StructUtils/InstancedStruct.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "SabotageShipWorldBridge"

DEFINE_LOG_CATEGORY_STATIC(LogSabotageShipWorld, Log, All);

void USabotageShipWorldBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Collection.InitializeDependency<UIncidentManager>();
	Collection.InitializeDependency<USabotageSubsystem>();
	Super::Initialize(Collection);

	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("SabotageIncidents"), this);
	}
	if (!Bus)
	{
		return;
	}
	auto Listen = [this, Bus](const FGameplayTag& Tag, void (USabotageShipWorldBridge::*Handler)(const FEventContext&))
	{
		Handles.Emplace(Tag, Bus->SubscribeNative(Tag, this, [this, Handler](const FEventContext& Context) { (this->*Handler)(Context); }));
	};
	Listen(SabotageTags::Event_Sabotage_Preparing, &USabotageShipWorldBridge::HandlePreparing);
	Listen(SabotageTags::Event_Sabotage_Committed, &USabotageShipWorldBridge::HandleCommitted);
	Listen(SabotageTags::Event_Sabotage_Interrupted, &USabotageShipWorldBridge::HandleActEnded);
	Listen(SabotageTags::Event_Sabotage_Solved, &USabotageShipWorldBridge::HandleActEnded);
	Listen(ShipWorldTags::Event_Incident_Resolved, &USabotageShipWorldBridge::HandleIncidentResolved);
}

void USabotageShipWorldBridge::Deinitialize()
{
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : Handles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	Handles.Reset();
	Super::Deinitialize();
}

FGameplayTag USabotageShipWorldBridge::FindChildOf(const FGameplayTagContainer& Tags, const FGameplayTag& Parent)
{
	for (const FGameplayTag& Tag : Tags)
	{
		if (Tag.MatchesTag(Parent) && Tag != Parent)
		{
			return Tag;
		}
	}
	return FGameplayTag();
}

void USabotageShipWorldBridge::HandlePreparing(const FEventContext& Context)
{
	const USabotageShipWorldSettings* Settings = GetDefault<USabotageShipWorldSettings>();
	UIncidentManager* Incidents = GetGameInstance()->GetSubsystem<UIncidentManager>();
	const USabotageSubsystem* Sabotage = GetGameInstance()->GetSubsystem<USabotageSubsystem>();
	if (!Incidents || !Sabotage || Settings->PreparationAlert.IsNull() || FMath::FRand() >= Settings->AlertChance)
	{
		return;
	}
	// The ship's AI does not report itself.
	const USabotageCase* Case = Sabotage->GetCase();
	const FSabotageSuspect* Culprit = Case ? Case->FindSuspect(Sabotage->DebugGetCulprit()) : nullptr;
	if (Culprit && Culprit->Kind.IsValid() && Culprit->Kind.MatchesAny(Settings->SilentSuspectKinds))
	{
		return;
	}
	const FGameplayTag Zone = FindChildOf(Context.AdditionalTags, FGameplayTag::RequestGameplayTag(TEXT("Zone"), /*ErrorIfNotFound*/ false));
	if (!Zone.IsValid())
	{
		return;
	}
	if (UIncidentDefinition* Alert = Settings->PreparationAlert.LoadSynchronous())
	{
		ClearAlert();
		Data.Alert = Incidents->TriggerIncidentFromDefinition(Alert, Zone, -1);
	}
}

void USabotageShipWorldBridge::HandleCommitted(const FEventContext& Context)
{
	ClearAlert();
	UIncidentManager* Incidents = GetGameInstance()->GetSubsystem<UIncidentManager>();
	if (!Incidents)
	{
		return;
	}
	const FGameplayTag Act = FindChildOf(Context.AdditionalTags, SabotageTags::Sabotage_Act);
	const FGameplayTag Zone = FindChildOf(Context.AdditionalTags, FGameplayTag::RequestGameplayTag(TEXT("Zone"), /*ErrorIfNotFound*/ false));
	const USabotageShipWorldSettings* Settings = GetDefault<USabotageShipWorldSettings>();
	if (!Zone.IsValid())
	{
		// An empty zone means the whole ship for incidents: never let one act black out everything.
		UE_LOG(LogSabotageShipWorld, Warning, TEXT("Act %s without a zone: no incident (give the site a Zone)."), *Act.ToString());
		return;
	}

	FGuid Started;
	const TSoftObjectPtr<UIncidentDefinition>* Mapped = Settings->ActIncidents.Find(Act);
	if (Mapped && !Mapped->IsNull())
	{
		if (UIncidentDefinition* Definition = Mapped->LoadSynchronous())
		{
			Started = Incidents->TriggerIncidentFromDefinition(Definition, Zone, -1);
		}
	}
	else if (Act.MatchesTag(SabotageTags::Sabotage_Act_Power))
	{
		Started = Incidents->CutPower(Zone, -1);
	}
	else
	{
		UE_LOG(LogSabotageShipWorld, Warning, TEXT("SabotageShipWorldBridge: no incident for act %s (Project Settings > Sabotage Ship World)."), *Act.ToString());
	}
	if (Started.IsValid())
	{
		Data.Sabotaged.AddUnique(Started);
	}
}

void USabotageShipWorldBridge::HandleActEnded(const FEventContext& Context)
{
	ClearAlert();
}

void USabotageShipWorldBridge::ClearAlert()
{
	if (!Data.Alert.IsValid())
	{
		return;
	}
	if (UIncidentManager* Incidents = GetGameInstance()->GetSubsystem<UIncidentManager>())
	{
		FShipIncident Incident;
		if (Incidents->GetIncident(Data.Alert, Incident) && !Incident.bIsResolved)
		{
			Incidents->ResolveIncident(Data.Alert);
		}
	}
	Data.Alert.Invalidate();
}

void USabotageShipWorldBridge::HandleIncidentResolved(const FEventContext& Context)
{
	if (const UIncidentManager* Incidents = GetGameInstance()->GetSubsystem<UIncidentManager>(); Incidents && Incidents->IsRestoring())
	{
		return; // a save being loaded: nobody repaired it, so nobody found out
	}
	FGuid Id;
	if (!FGuid::Parse(Context.Name.ToString(), Id) || !Data.Sabotaged.Contains(Id))
	{
		return;
	}
	Data.Sabotaged.Remove(Id);
	USabotageSubsystem* Sabotage = GetGameInstance()->GetSubsystem<USabotageSubsystem>();
	if (!Sabotage || !Sabotage->IsCaseActive())
	{
		return;
	}
	const FGameplayTag Zone = FindChildOf(Context.AdditionalTags, FGameplayTag::RequestGameplayTag(TEXT("Zone"), /*ErrorIfNotFound*/ false));
	Sabotage->AddNote(NAME_None, FText::Format(
		GameText::Get(TEXT("SabotageShipWorld.Note.Repaired"), LOCTEXT("Repaired", "The failure in {0} was no accident: someone did it.")),
		UIncidentManager::GetZoneDisplayName(Zone)));
}

FInstancedStruct USabotageShipWorldBridge::CaptureState_Implementation() const
{
	return FInstancedStruct::Make(Data);
}

void USabotageShipWorldBridge::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FSabotageIncidentsSaveData* Saved = InState.GetPtr<FSabotageIncidentsSaveData>())
	{
		Data = *Saved;
	}
}

#undef LOCTEXT_NAMESPACE
