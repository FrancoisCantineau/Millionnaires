#include "Map/Events/IncidentManager.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Event/GameplayEventBus.h"
#include "Map/Music/MusicBroadcastSubsystem.h"
#include "ShipWorldModule.h"
#include "ShipWorldSettings.h"
#include "ShipWorldTags.h"
#include "Time/GameClockSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "StructUtils/InstancedStruct.h"
#include "Text/GameTextSettings.h"

namespace ShipIncidents
{
	static FGameplayTag SeverityTag(EShipIncidentSeverity Severity)
	{
		switch (Severity)
		{
		case EShipIncidentSeverity::Critical: return ShipWorldTags::Incident_Severity_Critical;
		case EShipIncidentSeverity::Major: return ShipWorldTags::Incident_Severity_Major;
		default: return ShipWorldTags::Incident_Severity_Minor;
		}
	}

	static void AddPowerSystems(FGameplayTagContainer& Systems)
	{
		Systems.AddTag(ShipWorldTags::Incident_AffectsSystem_Power);
		Systems.AddTag(ShipWorldTags::Incident_AffectsSystem_Light);
		Systems.AddTag(ShipWorldTags::Incident_AffectsSystem_Transit);
		Systems.AddTag(ShipWorldTags::Incident_AffectsSystem_Door);
	}

	/** An electrical fault. A fire or a growth may cut the power too, but no breaker puts them out. */
	static bool IsPowerIncident(const FShipIncident& Incident)
	{
		return Incident.IncidentTag.MatchesTag(ShipWorldTags::Incident_Power);
	}

	/** Zone matches Filter exactly, or is a sub-zone of it when bIncludeSubZones. An empty filter matches all. */
	static bool ZoneMatches(const FGameplayTag& Zone, const FGameplayTag& Filter, bool bIncludeSubZones)
	{
		if (!Filter.IsValid())
		{
			return true;
		}
		return bIncludeSubZones ? Zone.MatchesTag(Filter) : Zone == Filter;
	}
}

// ---------------------------------------------------------------------------------------------
// Lifetime
// ---------------------------------------------------------------------------------------------

void UIncidentManager::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameClockSubsystem* Clock = Collection.InitializeDependency<UGameClockSubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("Incidents"), this);
	}
	if (Clock)
	{
		Clock->OnTimeRebased.AddDynamic(this, &UIncidentManager::HandleClockRebased);
	}
	if (Bus)
	{
		TWeakObjectPtr<UIncidentManager> WeakThis(this);
		QueryHandle = Bus->SubscribeNative(ShipWorldTags::Event_Incident_Query, this, [WeakThis](const FEventContext&)
		{
			if (const UIncidentManager* Self = WeakThis.Get())
			{
				Self->PublishActiveIncidents();
			}
		});
	}
}

void UIncidentManager::Deinitialize()
{
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		Bus->Unsubscribe(ShipWorldTags::Event_Incident_Query, QueryHandle);
	}
	QueryHandle.Reset();
	if (UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr)
	{
		Clock->OnTimeRebased.RemoveDynamic(this, &UIncidentManager::HandleClockRebased);
	}
	ActiveIncidents.Empty();
	DurationHandles.Empty();
	EscalationHandles.Empty();
	Super::Deinitialize();
}

UIncidentManager* UIncidentManager::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr;
}

double UIncidentManager::Now() const
{
	const UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr;
	return Clock ? Clock->GetGameTimeSeconds() : 0.0;
}

double UIncidentManager::GetAge(const FShipIncident& Incident) const
{
	return FMath::Max(Now() - Incident.StartGameTime, 0.0);
}

FShipIncident* UIncidentManager::FindIncident(const FGuid& IncidentID)
{
	return ActiveIncidents.FindByPredicate([&IncidentID](const FShipIncident& I) { return I.IncidentID == IncidentID; });
}

const FShipIncident* UIncidentManager::FindIncident(const FGuid& IncidentID) const
{
	return ActiveIncidents.FindByPredicate([&IncidentID](const FShipIncident& I) { return I.IncidentID == IncidentID; });
}

// ---------------------------------------------------------------------------------------------
// Starting
// ---------------------------------------------------------------------------------------------

FGuid UIncidentManager::TriggerIncident(FShipIncident Incident)
{
	Incident.IncidentID = FGuid::NewGuid();
	Incident.bIsResolved = false;
	Incident.EscalationStage = 0;
	Incident.StartGameTime = Now();
	if (const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
	{
		Incident.StartTime = World->GetTimeSeconds();
	}
	return AddIncident(MoveTemp(Incident), true);
}

FGuid UIncidentManager::TriggerIncidentFromDefinition(UIncidentDefinition* Definition, FGameplayTag Zone, int32 Floor)
{
	if (!Definition)
	{
		UE_LOG(LogShipWorld, Warning, TEXT("[Incidents] TriggerIncidentFromDefinition: no definition."));
		return FGuid();
	}

	FShipIncident Incident;
	Incident.Definition = Definition;
	Incident.IncidentTag = Definition->IncidentTag;
	Incident.AffectedZone = Zone;
	Incident.AffectedFloor = Floor;
	Incident.AffectedSystems = Definition->AffectedSystems;
	Incident.Severity = Definition->InitialSeverity;
	Incident.bHasDuration = Definition->AutoResolveAfterSeconds > 0.f;
	Incident.Duration = Definition->AutoResolveAfterSeconds;
	return TriggerIncident(Incident);
}

FGuid UIncidentManager::AddIncident(FShipIncident Incident, bool bAnnounce)
{
	const FGuid ID = Incident.IncidentID;
	ActiveIncidents.Add(Incident);

	ScheduleTimers(Incident, Incident.bHasDuration ? Incident.Duration : -1.0);

	UE_LOG(LogShipWorld, Log, TEXT("[Incidents] %s in %s (floor %d), severity %d"), *Incident.IncidentTag.ToString(),
		Incident.AffectedZone.IsValid() ? *Incident.AffectedZone.ToString() : TEXT("whole ship"), Incident.AffectedFloor, static_cast<int32>(Incident.Severity));

	if (bAnnounce && Incident.Definition)
	{
		Announce(Incident.Definition->AnnouncementSound, Incident.AffectedZone);
	}

	OnIncidentTriggered.Broadcast(Incident);
	Publish(ShipWorldTags::Event_Incident_Triggered, Incident);
	return ID;
}

void UIncidentManager::ScheduleTimers(const FShipIncident& Incident, double RemainingDuration)
{
	ClearTimers(Incident.IncidentID);

	UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr;
	if (!Clock)
	{
		return;
	}

	if (RemainingDuration >= 0.0)
	{
		const FGuid ID = Incident.IncidentID;
		TWeakObjectPtr<UIncidentManager> WeakThis(this);
		DurationHandles.Add(ID, Clock->ScheduleNativeIn(RemainingDuration, this, [WeakThis, ID]()
		{
			if (UIncidentManager* Self = WeakThis.Get())
			{
				Self->DurationHandles.Remove(ID);
				Self->ResolveIncident(ID);
			}
		}));
	}

	ScheduleNextEscalation(Incident);
}

void UIncidentManager::ScheduleNextEscalation(const FShipIncident& Incident)
{
	if (int32* Existing = EscalationHandles.Find(Incident.IncidentID))
	{
		if (UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr)
		{
			Clock->CancelScheduled(*Existing);
		}
		EscalationHandles.Remove(Incident.IncidentID);
	}

	const UIncidentDefinition* Definition = Incident.Definition;
	if (!Definition || !Definition->Escalation.IsValidIndex(Incident.EscalationStage))
	{
		return;
	}

	UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr;
	if (!Clock)
	{
		return;
	}

	const int32 StageIndex = Incident.EscalationStage;
	const double FireTime = Incident.StartGameTime + Definition->Escalation[StageIndex].AfterSeconds;
	const FGuid ID = Incident.IncidentID;
	TWeakObjectPtr<UIncidentManager> WeakThis(this);
	EscalationHandles.Add(ID, Clock->ScheduleNativeAt(FireTime, this, [WeakThis, ID, StageIndex]()
	{
		if (UIncidentManager* Self = WeakThis.Get())
		{
			Self->EscalationHandles.Remove(ID);
			Self->ApplyEscalationStage(ID, StageIndex);
		}
	}));
}

void UIncidentManager::ClearTimers(const FGuid& IncidentID)
{
	UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr;
	int32 Handle = 0;
	if (DurationHandles.RemoveAndCopyValue(IncidentID, Handle) && Clock)
	{
		Clock->CancelScheduled(Handle);
	}
	if (EscalationHandles.RemoveAndCopyValue(IncidentID, Handle) && Clock)
	{
		Clock->CancelScheduled(Handle);
	}
}

// ---------------------------------------------------------------------------------------------
// Escalation
// ---------------------------------------------------------------------------------------------

bool UIncidentManager::EscalateIncident(FGuid IncidentID)
{
	const FShipIncident* Incident = FindIncident(IncidentID);
	if (!Incident || !Incident->Definition || !Incident->Definition->Escalation.IsValidIndex(Incident->EscalationStage))
	{
		return false;
	}
	ApplyEscalationStage(IncidentID, Incident->EscalationStage);
	return true;
}

void UIncidentManager::ApplyEscalationStage(const FGuid& IncidentID, int32 StageIndex)
{
	FShipIncident* Incident = FindIncident(IncidentID);
	if (!Incident || !Incident->Definition || Incident->EscalationStage != StageIndex
		|| !Incident->Definition->Escalation.IsValidIndex(StageIndex))
	{
		return;
	}

	const FIncidentEscalationStage& Stage = Incident->Definition->Escalation[StageIndex];
	Incident->EscalationStage = StageIndex + 1;
	if (Stage.Severity > Incident->Severity)
	{
		Incident->Severity = Stage.Severity;
	}
	Incident->AffectedSystems.AppendTags(Stage.AddSystems);

	// Copy: spreading adds incidents to the array and may move it.
	const FShipIncident Updated = *Incident;

	UE_LOG(LogShipWorld, Log, TEXT("[Incidents] %s in %s escalates (step %d, severity %d)"), *Updated.IncidentTag.ToString(),
		*Updated.AffectedZone.ToString(), Updated.EscalationStage, static_cast<int32>(Updated.Severity));

	Announce(Stage.AnnouncementSound, Updated.AffectedZone);

	OnIncidentEscalated.Broadcast(Updated);
	// Receivers only listen to Triggered / Resolved: tell them again so they see the new systems.
	OnIncidentTriggered.Broadcast(Updated);
	Publish(ShipWorldTags::Event_Incident_Escalated, Updated);

	if (Updated.SpreadDepth < Updated.Definition->MaxSpreadDepth)
	{
		TArray<FGameplayTag> Targets;
		Stage.SpreadToZones.GetGameplayTagArray(Targets);
		if (Stage.bSpreadToNeighbours)
		{
			if (const FShipZoneInfo* ZoneInfo = GetDefault<UShipWorldSettings>()->FindZone(Updated.AffectedZone))
			{
				TArray<FGameplayTag> Neighbours;
				ZoneInfo->Neighbours.GetGameplayTagArray(Neighbours);
				for (const FGameplayTag& Neighbour : Neighbours)
				{
					Targets.AddUnique(Neighbour);
				}
			}
		}
		for (const FGameplayTag& Target : Targets)
		{
			SpreadIncident(Updated, Target);
		}
	}

	if (const FShipIncident* StillThere = FindIncident(IncidentID))
	{
		ScheduleNextEscalation(*StillThere);
	}
}

void UIncidentManager::SpreadIncident(const FShipIncident& Source, const FGameplayTag& TargetZone)
{
	if (!TargetZone.IsValid() || TargetZone == Source.AffectedZone)
	{
		return;
	}

	// Already burning there: don't stack.
	for (const FShipIncident& Existing : ActiveIncidents)
	{
		if (Existing.IncidentTag == Source.IncidentTag && Existing.AffectedZone == TargetZone)
		{
			return;
		}
	}

	FShipIncident Spread;
	Spread.Definition = Source.Definition;
	Spread.IncidentTag = Source.IncidentTag;
	Spread.AffectedZone = TargetZone;
	Spread.AffectedFloor = -1;
	Spread.AffectedSystems = Source.Definition ? Source.Definition->AffectedSystems : Source.AffectedSystems;
	Spread.Severity = Source.Definition ? Source.Definition->InitialSeverity : Source.Severity;
	Spread.SourceIncidentID = Source.IncidentID;
	Spread.SpreadDepth = Source.SpreadDepth + 1;
	TriggerIncident(Spread);
}

void UIncidentManager::SetIncidentSeverity(FGuid IncidentID, EShipIncidentSeverity NewSeverity)
{
	FShipIncident* Incident = FindIncident(IncidentID);
	if (!Incident || Incident->Severity == NewSeverity)
	{
		return;
	}
	Incident->Severity = NewSeverity;
	const FShipIncident Updated = *Incident;
	OnIncidentEscalated.Broadcast(Updated);
	OnIncidentTriggered.Broadcast(Updated);
	Publish(ShipWorldTags::Event_Incident_Escalated, Updated);
}

// ---------------------------------------------------------------------------------------------
// Resolving
// ---------------------------------------------------------------------------------------------

void UIncidentManager::ResolveIncident(FGuid IncidentID)
{
	FShipIncident* Found = FindIncident(IncidentID);
	if (!Found || Found->bIsResolved)
	{
		return;
	}

	Found->bIsResolved = true;
	FShipIncident Resolved = *Found;
	ClearTimers(IncidentID);

	// Remove first, then broadcast: listeners asking "is anything still affecting me?"
	// (IsSystemAffected) must not see the incident being resolved.
	ActiveIncidents.RemoveAll([&IncidentID](const FShipIncident& I) { return I.IncidentID == IncidentID; });

	UE_LOG(LogShipWorld, Log, TEXT("[Incidents] %s in %s resolved"), *Resolved.IncidentTag.ToString(), *Resolved.AffectedZone.ToString());
	OnIncidentResolved.Broadcast(Resolved);
	Publish(ShipWorldTags::Event_Incident_Resolved, Resolved);

	// What spread from it goes with it, if its data says so.
	if (Resolved.Definition && Resolved.Definition->bResolvingSourceResolvesSpread)
	{
		TArray<FGuid> Children;
		for (const FShipIncident& Incident : ActiveIncidents)
		{
			if (Incident.SourceIncidentID == IncidentID)
			{
				Children.Add(Incident.IncidentID);
			}
		}
		for (const FGuid& Child : Children)
		{
			ResolveIncident(Child);
		}
	}
}

void UIncidentManager::ResolveAllIncidentsInZone(FGameplayTag Zone)
{
	ResolveIncidentsMatching(FGameplayTag(), Zone, false);
}

int32 UIncidentManager::ResolveIncidentsMatching(FGameplayTag IncidentTag, FGameplayTag Zone, bool bIncludeSubZones)
{
	TArray<FGuid> ToResolve;
	for (const FShipIncident& Incident : ActiveIncidents)
	{
		if (IncidentTag.IsValid() && !Incident.IncidentTag.MatchesTag(IncidentTag))
		{
			continue;
		}
		if (Zone.IsValid() && !ShipIncidents::ZoneMatches(Incident.AffectedZone, Zone, bIncludeSubZones))
		{
			continue;
		}
		ToResolve.Add(Incident.IncidentID);
	}

	int32 Count = 0;
	for (const FGuid& ID : ToResolve)
	{
		if (FindIncident(ID)) // may already be gone with its source
		{
			ResolveIncident(ID);
			++Count;
		}
	}
	return Count;
}

void UIncidentManager::ResolveAllIncidents()
{
	TArray<FGuid> ToResolve;
	for (const FShipIncident& Incident : ActiveIncidents)
	{
		ToResolve.Add(Incident.IncidentID);
	}
	for (const FGuid& ID : ToResolve)
	{
		ResolveIncident(ID);
	}
}

// ---------------------------------------------------------------------------------------------
// Power
// ---------------------------------------------------------------------------------------------

FGuid UIncidentManager::CutPower(FGameplayTag Zone, int32 Floor)
{
	for (const FShipIncident& Existing : ActiveIncidents)
	{
		// By system and not by tag: a short circuit is an electrical fault that leaves the current on.
		if (Existing.AffectedSystems.HasTagExact(ShipWorldTags::Incident_AffectsSystem_Power)
			&& Existing.AffectedZone == Zone && Existing.AffectedFloor == Floor)
		{
			return Existing.IncidentID; // already dark: don't stack a second cut
		}
	}

	if (UIncidentDefinition* Definition = GetDefault<UShipWorldSettings>()->PowerCutDefinition.LoadSynchronous())
	{
		FShipIncident Incident;
		Incident.Definition = Definition;
		Incident.IncidentTag = Definition->IncidentTag.IsValid() ? Definition->IncidentTag : ShipWorldTags::Incident_Power;
		Incident.AffectedZone = Zone;
		Incident.AffectedFloor = Floor;
		Incident.AffectedSystems = Definition->AffectedSystems;
		if (Incident.AffectedSystems.IsEmpty())
		{
			ShipIncidents::AddPowerSystems(Incident.AffectedSystems);
		}
		Incident.Severity = Definition->InitialSeverity;
		Incident.bHasDuration = Definition->AutoResolveAfterSeconds > 0.f;
		Incident.Duration = Definition->AutoResolveAfterSeconds;
		return TriggerIncident(Incident);
	}

	FShipIncident Incident;
	Incident.IncidentTag = ShipWorldTags::Incident_Power;
	Incident.AffectedZone = Zone;
	Incident.AffectedFloor = Floor;
	Incident.Severity = EShipIncidentSeverity::Major;
	ShipIncidents::AddPowerSystems(Incident.AffectedSystems);
	return TriggerIncident(Incident);
}

bool UIncidentManager::CanRestorePower(FGameplayTag Zone, int32 Floor) const
{
	return !ActiveIncidents.ContainsByPredicate([&Zone, Floor](const FShipIncident& Incident)
	{
		return !ShipIncidents::IsPowerIncident(Incident) && DoesIncidentAffect(Incident, ShipWorldTags::Incident_AffectsSystem_Power, Zone, Floor);
	});
}

int32 UIncidentManager::RestorePower(FGameplayTag Zone, int32 Floor, bool bIncludeSubZones)
{
	TArray<FGuid> ToResolve;
	for (const FShipIncident& Incident : ActiveIncidents)
	{
		if (!ShipIncidents::IsPowerIncident(Incident))
		{
			continue;
		}
		if (Zone.IsValid() && !ShipIncidents::ZoneMatches(Incident.AffectedZone, Zone, bIncludeSubZones))
		{
			continue;
		}
		if (Floor >= 0 && Incident.AffectedFloor >= 0 && Incident.AffectedFloor != Floor)
		{
			continue;
		}
		ToResolve.Add(Incident.IncidentID);
	}

	int32 Count = 0;
	for (const FGuid& ID : ToResolve)
	{
		if (FindIncident(ID))
		{
			ResolveIncident(ID);
			++Count;
		}
	}
	return Count;
}

bool UIncidentManager::IsPowerCut(FGameplayTag Zone, int32 Floor) const
{
	return IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Power, Zone, Floor);
}

// ---------------------------------------------------------------------------------------------
// Reading
// ---------------------------------------------------------------------------------------------

TArray<FShipIncident> UIncidentManager::GetActiveIncidents() const
{
	return ActiveIncidents;
}

TArray<FShipIncident> UIncidentManager::GetActiveIncidentsInZone(FGameplayTag Zone) const
{
	TArray<FShipIncident> Result;
	for (const FShipIncident& Incident : ActiveIncidents)
	{
		if (Incident.AffectedZone == Zone)
		{
			Result.Add(Incident);
		}
	}
	return Result;
}

TArray<FShipIncident> UIncidentManager::GetActiveIncidentsOnFloor(int32 FloorIndex) const
{
	TArray<FShipIncident> Result;
	for (const FShipIncident& Incident : ActiveIncidents)
	{
		if (Incident.AffectedFloor == FloorIndex || Incident.AffectedFloor == -1)
		{
			Result.Add(Incident);
		}
	}
	return Result;
}

bool UIncidentManager::HasActiveIncident(FGameplayTag IncidentTag, FGameplayTag Zone) const
{
	for (const FShipIncident& Incident : ActiveIncidents)
	{
		if (Incident.IncidentTag == IncidentTag && Incident.AffectedZone == Zone)
		{
			return true;
		}
	}
	return false;
}

bool UIncidentManager::GetIncident(FGuid IncidentID, FShipIncident& OutIncident) const
{
	if (const FShipIncident* Incident = FindIncident(IncidentID))
	{
		OutIncident = *Incident;
		return true;
	}
	return false;
}

bool UIncidentManager::GetHighestSeverity(FGameplayTag Zone, int32 Floor, EShipIncidentSeverity& OutSeverity) const
{
	bool bFound = false;
	OutSeverity = EShipIncidentSeverity::Minor;
	for (const FShipIncident& Incident : ActiveIncidents)
	{
		if (DoesIncidentAffect(Incident, FGameplayTag(), Zone, Floor))
		{
			if (!bFound || Incident.Severity > OutSeverity)
			{
				OutSeverity = Incident.Severity;
			}
			bFound = true;
		}
	}
	return bFound;
}

FText UIncidentManager::GetZoneDisplayName(FGameplayTag Zone)
{
	if (!Zone.IsValid())
	{
		return GameText::Get(TEXT("ShipIncidents.WholeShip"), NSLOCTEXT("ShipIncidents", "WholeShip", "Whole ship"));
	}
	if (const FShipZoneInfo* Info = GetDefault<UShipWorldSettings>()->FindZone(Zone))
	{
		if (!Info->DisplayName.IsEmpty())
		{
			return Info->DisplayName;
		}
	}
	return FText::FromName(Zone.GetTagName());
}

FShipIncidentDisplay UIncidentManager::MakeDisplay(const FShipIncident& Incident) const
{
	FShipIncidentDisplay Display;
	Display.IncidentID = Incident.IncidentID;
	Display.IncidentTag = Incident.IncidentTag;
	Display.Zone = Incident.AffectedZone;
	Display.ZoneName = GetZoneDisplayName(Incident.AffectedZone);
	Display.Severity = Incident.Severity;
	Display.AgeSeconds = GetAge(Incident);
	Display.bIsSpread = Incident.SourceIncidentID.IsValid();

	if (const UIncidentDefinition* Definition = Incident.Definition)
	{
		Display.Title = Definition->Title;
		Display.Description = Definition->Description;
		Display.ResolutionHint = Definition->ResolutionHint;
		if (Definition->Escalation.IsValidIndex(Incident.EscalationStage))
		{
			const double FireTime = Incident.StartGameTime + Definition->Escalation[Incident.EscalationStage].AfterSeconds;
			Display.SecondsToNextEscalation = FMath::Max(FireTime - Now(), 0.0);
		}
	}
	if (Display.Title.IsEmpty())
	{
		Display.Title = FText::FromName(Incident.IncidentTag.GetTagName());
	}
	return Display;
}

TArray<FShipIncidentDisplay> UIncidentManager::GetDashboardEntries() const
{
	TArray<FShipIncidentDisplay> Entries;
	Entries.Reserve(ActiveIncidents.Num());
	for (const FShipIncident& Incident : ActiveIncidents)
	{
		Entries.Add(MakeDisplay(Incident));
	}
	Entries.Sort([](const FShipIncidentDisplay& A, const FShipIncidentDisplay& B)
	{
		if (A.Severity != B.Severity)
		{
			return A.Severity > B.Severity;
		}
		return A.AgeSeconds > B.AgeSeconds;
	});
	return Entries;
}

bool UIncidentManager::DoesIncidentAffect(const FShipIncident& Incident, FGameplayTag System, FGameplayTag Zone, int32 Floor)
{
	if (System.IsValid() && !Incident.AffectedSystems.HasTag(System))
	{
		return false;
	}
	if (Incident.AffectedZone.IsValid() && !Zone.MatchesTag(Incident.AffectedZone))
	{
		return false;
	}
	if (Incident.AffectedFloor >= 0 && Floor >= 0 && Incident.AffectedFloor != Floor)
	{
		return false;
	}
	return true;
}

bool UIncidentManager::IsSystemAffected(FGameplayTag System, FGameplayTag Zone, int32 Floor) const
{
	for (const FShipIncident& Incident : ActiveIncidents)
	{
		if (DoesIncidentAffect(Incident, System, Zone, Floor))
		{
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------------------------
// Outputs
// ---------------------------------------------------------------------------------------------

void UIncidentManager::Announce(USoundBase* Sound, const FGameplayTag& Zone) const
{
	if (!Sound)
	{
		return;
	}
	if (UMusicBroadcastSubsystem* Broadcast = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMusicBroadcastSubsystem>() : nullptr)
	{
		Broadcast->PlayOneShot(Sound, Zone);
	}
}

void UIncidentManager::Publish(const FGameplayTag& EventTag, const FShipIncident& Incident) const
{
	if (!GetDefault<UShipWorldSettings>()->bPublishIncidentsOnEventBus)
	{
		return;
	}
	UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}

	FEventContext Context;
	Context.EventTag = EventTag;
	Context.AdditionalTags.AddTag(Incident.IncidentTag);
	if (Incident.AffectedZone.IsValid())
	{
		Context.AdditionalTags.AddTag(Incident.AffectedZone);
	}
	Context.AdditionalTags.AddTag(ShipIncidents::SeverityTag(Incident.Severity));
	Context.AdditionalTags.AppendTags(Incident.AffectedSystems); // Incident.AffectsSystem.Power...
	Context.Magnitude = static_cast<float>(Incident.Severity);
	Context.Name = FName(*Incident.IncidentID.ToString());
	if (const UWorld* World = GetGameInstance()->GetWorld())
	{
		Context.WorldTimeSeconds = World->GetTimeSeconds();
	}
	Bus->Broadcast(EventTag, Context);
}

void UIncidentManager::PublishActiveIncidents() const
{
	// Copy: a receiver may start or resolve an incident.
	const TArray<FShipIncident> Running = ActiveIncidents;
	for (const FShipIncident& Incident : Running)
	{
		if (FindIncident(Incident.IncidentID))
		{
			Publish(ShipWorldTags::Event_Incident_Active, Incident);
		}
	}
}

void UIncidentManager::HandleClockRebased(double Delta)
{
	// Ages stay the same: start times move with the clock (scheduled calls are moved by the clock).
	for (FShipIncident& Incident : ActiveIncidents)
	{
		Incident.StartGameTime += Delta;
	}
}

// ---------------------------------------------------------------------------------------------
// Save
// ---------------------------------------------------------------------------------------------

bool UIncidentManager::ClaimStartingProblem(FName Id)
{
	bool bAlreadyHappened = false;
	StartingProblems.Add(Id, &bAlreadyHappened);
	return !bAlreadyHappened;
}

FInstancedStruct UIncidentManager::CaptureState_Implementation() const
{
	FShipIncidentsSaveData Data;
	Data.StartingProblems = StartingProblems;
	UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr;

	for (const FShipIncident& Incident : ActiveIncidents)
	{
		FShipIncidentSaveRecord& Record = Data.Incidents.AddDefaulted_GetRef();
		Record.Incident = Incident;
		Record.Incident.Definition = nullptr; // kept by path below
		Record.Definition = Incident.Definition;
		Record.AgeSeconds = GetAge(Incident);
		Record.RemainingDuration = -1.0;
		if (const int32* Handle = DurationHandles.Find(Incident.IncidentID))
		{
			const double FireTime = Clock ? Clock->GetScheduledTime(*Handle) : -1.0;
			if (FireTime >= 0.0)
			{
				Record.RemainingDuration = FMath::Max(FireTime - Now(), 0.0);
			}
		}
	}
	return FInstancedStruct::Make(Data);
}

void UIncidentManager::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FShipIncidentsSaveData* Data = InState.GetPtr<FShipIncidentsSaveData>();
	if (!Data)
	{
		return;
	}

	StartingProblems = Data->StartingProblems;

	// Receivers must see the current incidents go away before the saved ones come back.
	bRestoring = true;
	ResolveAllIncidents();

	for (const FShipIncidentSaveRecord& Record : Data->Incidents)
	{
		FShipIncident Incident = Record.Incident;
		Incident.Definition = Record.Definition.LoadSynchronous();
		Incident.bIsResolved = false;
		Incident.StartGameTime = Now() - Record.AgeSeconds;
		ActiveIncidents.Add(Incident);
		ScheduleTimers(Incident, Record.RemainingDuration);
		OnIncidentTriggered.Broadcast(Incident);
	}

	bRestoring = false;

	UE_LOG(LogShipWorld, Log, TEXT("[Incidents] Restored %d incident(s)."), ActiveIncidents.Num());
	OnIncidentsRestored.Broadcast();
	PublishActiveIncidents();
}
