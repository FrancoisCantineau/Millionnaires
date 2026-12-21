#include "MetroNetworkSubsystem.h"

#include "Core/GameplayEventContext.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "HAL/IConsoleManager.h"
#include "Text/GameTextSettings.h"
#include "Time/GameClockSubsystem.h"
#include "MetroModule.h"
#include "MetroNetworkDefinition.h"
#include "MetroSettings.h"
#include "MetroStation.h"
#include "MetroTags.h"
#include "Sound/SoundBase.h"
#include "SplineFollowerComponent.h"
#include "StructUtils/InstancedStruct.h"

#define LOCTEXT_NAMESPACE "MetroNetwork"

namespace MetroNetworkPrivate
{
	static FText Format(FName Key, const FText& Default, const FFormatNamedArguments& Args)
	{
		return FText::Format(GameText::Get(Key, Default), Args);
	}
}

// --- Lifetime -----------------------------------------------------------------------------------

void UMetroNetworkSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Collection.InitializeDependency<UGameplayEventBus>();
	UGameClockSubsystem* Clock = Collection.InitializeDependency<UGameClockSubsystem>();
	Super::Initialize(Collection);

	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("Metro"), this);
	}
	if (Clock)
	{
		Clock->OnHourChanged.AddDynamic(this, &UMetroNetworkSubsystem::HandleHourChanged);
	}

	RandomSeed = FMath::Rand();
	Network = GetDefault<UMetroSettings>()->Network.LoadSynchronous();
	BuildRuntime();
	ListenToBus();
}

void UMetroNetworkSubsystem::Deinitialize()
{
	StopListening();
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGameClockSubsystem* Clock = GI->GetSubsystem<UGameClockSubsystem>())
		{
			Clock->OnHourChanged.RemoveDynamic(this, &UMetroNetworkSubsystem::HandleHourChanged);
		}
	}
	LoadedTrains.Reset();
	LoadedStations.Reset();
	Super::Deinitialize();
}

UMetroNetworkSubsystem* UMetroNetworkSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UMetroNetworkSubsystem>() : nullptr;
}

void UMetroNetworkSubsystem::ListenToBus()
{
	UGameInstance* GI = GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}

	TArray<FGameplayTag> Tags = {
		MetroTags::Event_Metro_UnlockRequested,
		MetroTags::Event_Metro_RestoreRequested,
		MetroTags::Event_Metro_RepairRequested
	};
	for (const FGameplayTag& Tag : GetDefault<UMetroSettings>()->UnlockEventTags)
	{
		if (Tag.IsValid())
		{
			Tags.AddUnique(Tag);
		}
	}

	TWeakObjectPtr<UMetroNetworkSubsystem> WeakThis(this);
	for (const FGameplayTag& Tag : Tags)
	{
		const FDelegateHandle Handle = Bus->SubscribeNative(Tag, this, [WeakThis](const FEventContext& Context)
		{
			if (UMetroNetworkSubsystem* Self = WeakThis.Get())
			{
				Self->HandleBusEvent(Context);
			}
		});
		BusHandles.Emplace(Tag, Handle);
	}
}

void UMetroNetworkSubsystem::StopListening()
{
	UGameInstance* GI = GetGameInstance();
	if (UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Entry : BusHandles)
		{
			Bus->Unsubscribe(Entry.Key, Entry.Value);
		}
	}
	BusHandles.Reset();
}

void UMetroNetworkSubsystem::HandleBusEvent(const FEventContext& Context)
{
	if (Context.EventTag == MetroTags::Event_Metro_RestoreRequested)
	{
		FText Reason;
		RestoreStation(Context.Name, Context.Instigator.Get(), Reason);
		return;
	}
	if (Context.EventTag == MetroTags::Event_Metro_RepairRequested)
	{
		if (!RepairTrain(Context.Name, Context.Instigator.Get()))
		{
			RepairSegment(Context.Name);
		}
		return;
	}
	// Unlock events (ours and the settings' ones): every tag in the event that is a branch.
	for (const FGameplayTag& Tag : Context.AdditionalTags)
	{
		UnlockBranch(Tag);
	}
}

// --- Network ------------------------------------------------------------------------------------

void UMetroNetworkSubsystem::SetNetwork(UMetroNetworkDefinition* InNetwork)
{
	Network = InNetwork;
	BuildRuntime();
	OnNetworkChanged.Broadcast();
}

void UMetroNetworkSubsystem::ResetNetwork()
{
	StationStates.Reset();
	SegmentStates.Reset();
	TrainStates.Reset();
	UnlockedBranches.Reset();
	BuildRuntime();
	for (const TPair<FName, TWeakObjectPtr<USplineFollowerComponent>>& Entry : LoadedTrains)
	{
		PushTrainStateToActor(Entry.Key);
	}
	OnNetworkRestored.Broadcast();
	OnNetworkChanged.Broadcast();
}

void UMetroNetworkSubsystem::BuildRuntime()
{
	if (!Network)
	{
		return;
	}

	// Keep what is already known (a save restored before, power given by bridges), add the rest.
	for (const FMetroStationDef& Def : Network->Stations)
	{
		if (!StationStates.Contains(Def.Id))
		{
			FStationRuntime Runtime;
			Runtime.bRestored = !Def.bStartsDormant;
			StationStates.Add(Def.Id, Runtime);
		}
	}
	for (const FMetroSegmentDef& Def : Network->Segments)
	{
		SegmentStates.FindOrAdd(Def.Id);
	}
	for (const FMetroTrainDef& Def : Network->Trains)
	{
		TrainStates.FindOrAdd(Def.Id);
	}

	TGuardValue<bool> Quiet(bQuiet, true);
	for (const FMetroStationDef& Def : Network->Stations)
	{
		RefreshStation(Def.Id, false);
	}
	for (const FMetroSegmentDef& Def : Network->Segments)
	{
		RefreshSegment(Def.Id, false);
	}
}

TArray<FName> UMetroNetworkSubsystem::GetStationsOfLine(FName LineId) const
{
	const FMetroLineDef* Line = Network ? Network->FindLine(LineId) : nullptr;
	return Line ? Line->Stations : TArray<FName>();
}

// --- Stations -----------------------------------------------------------------------------------

FMetroStationStatus UMetroNetworkSubsystem::MakeStationStatus(const FMetroStationDef& Def) const
{
	FMetroStationStatus Status;
	Status.Id = Def.Id;
	Status.Name = Def.Name.IsEmpty() ? FText::FromName(Def.Id) : Def.Name;
	Status.Zone = Def.Zone;
	Status.MapRoomId = Def.MapRoomId.IsNone() ? Def.Id : Def.MapRoomId;
	if (const FStationRuntime* Runtime = StationStates.Find(Def.Id))
	{
		Status.State = Runtime->State;
		Status.bPowered = Runtime->bPowered;
		Status.bRestored = Runtime->bRestored;
	}
	return Status;
}

TArray<FMetroStationStatus> UMetroNetworkSubsystem::GetStations() const
{
	TArray<FMetroStationStatus> Result;
	if (Network)
	{
		for (const FMetroStationDef& Def : Network->Stations)
		{
			Result.Add(MakeStationStatus(Def));
		}
	}
	return Result;
}

bool UMetroNetworkSubsystem::GetStationStatus(FName StationId, FMetroStationStatus& OutStatus) const
{
	const FMetroStationDef* Def = Network ? Network->FindStation(StationId) : nullptr;
	if (!Def)
	{
		return false;
	}
	OutStatus = MakeStationStatus(*Def);
	return true;
}

bool UMetroNetworkSubsystem::IsStationOpen(FName StationId) const
{
	const FStationRuntime* Runtime = StationStates.Find(StationId);
	return !Runtime || Runtime->State == EMetroStationState::Open;
}

FText UMetroNetworkSubsystem::GetStationName(FName StationId) const
{
	const FMetroStationDef* Def = Network ? Network->FindStation(StationId) : nullptr;
	return (Def && !Def->Name.IsEmpty()) ? Def->Name : FText::FromName(StationId);
}

bool UMetroNetworkSubsystem::RestoreStation(FName StationId, AActor* Instigator, FText& OutReason)
{
	FStationRuntime* Runtime = StationStates.Find(StationId);
	if (!Runtime)
	{
		OutReason = GameText::Get(TEXT("Metro.Restore.Unknown"), LOCTEXT("RestoreUnknown", "This console is not connected to the network."));
		return false;
	}
	if (Runtime->bRestored)
	{
		OutReason = GameText::Get(TEXT("Metro.Restore.Already"), LOCTEXT("RestoreAlready", "The station is already in service."));
		return false;
	}
	if (!Runtime->bPowered)
	{
		OutReason = GameText::Get(TEXT("Metro.Restore.NoPower"), LOCTEXT("RestoreNoPower", "No power. Bring the station's power back first."));
		return false;
	}

	Runtime->bRestored = true;
	OutReason = FText::GetEmpty();
	UE_LOG(LogMetro, Log, TEXT("[Network] Station %s restarted"), *StationId.ToString());

	const FMetroStationDef* Def = Network ? Network->FindStation(StationId) : nullptr;
	Publish(MetroTags::Event_Metro_Station_Restored, StationId, 1.f, Def ? Def->Zone : FGameplayTag(), Instigator);
	if (!bQuiet)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Station"), GetStationName(StationId));
		AnnounceText(MetroNetworkPrivate::Format(TEXT("Metro.Announce.StationRestored"),
			LOCTEXT("StationRestored", "{Station} station is back in service."), Args), {}, NAME_None, MetroTags::Metro_Announcement_Service);
	}
	RefreshStation(StationId);
	return true;
}

void UMetroNetworkSubsystem::SetStationPowered(FName StationId, bool bPowered)
{
	FStationRuntime* Runtime = StationStates.Find(StationId);
	if (Runtime && Runtime->bPowered != bPowered)
	{
		Runtime->bPowered = bPowered;
		RefreshStation(StationId);
		// The speakers of a station that just got power back are alive again: boards refresh.
		NotifyLiveStations(StationId);
	}
}

void UMetroNetworkSubsystem::CloseStation(FName StationId, FName Reason)
{
	if (FStationRuntime* Runtime = StationStates.Find(StationId))
	{
		Runtime->CloseReasons.Add(Reason.IsNone() ? FName(TEXT("Default")) : Reason);
		RefreshStation(StationId);
	}
}

void UMetroNetworkSubsystem::ReopenStation(FName StationId, FName Reason)
{
	if (FStationRuntime* Runtime = StationStates.Find(StationId))
	{
		Runtime->CloseReasons.Remove(Reason.IsNone() ? FName(TEXT("Default")) : Reason);
		RefreshStation(StationId);
	}
}

FName UMetroNetworkSubsystem::FindStationForZone(FGameplayTag Zone) const
{
	if (!Network || !Zone.IsValid())
	{
		return NAME_None;
	}
	// The most specific station zone that Zone is (or is inside of).
	FName Best;
	int32 BestDepth = -1;
	for (const FMetroStationDef& Def : Network->Stations)
	{
		if (Def.Zone.IsValid() && Zone.MatchesTag(Def.Zone))
		{
			int32 Depth = 0;
			for (const TCHAR Char : Def.Zone.ToString())
			{
				Depth += Char == TEXT('.') ? 1 : 0;
			}
			if (Depth > BestDepth)
			{
				BestDepth = Depth;
				Best = Def.Id;
			}
		}
	}
	return Best;
}

void UMetroNetworkSubsystem::RefreshStation(FName StationId, bool bAnnounce)
{
	FStationRuntime* Runtime = StationStates.Find(StationId);
	if (!Runtime)
	{
		return;
	}

	EMetroStationState NewState = EMetroStationState::Open;
	if (!Runtime->bRestored)
	{
		NewState = EMetroStationState::Dormant;
	}
	else if (!Runtime->bPowered)
	{
		NewState = EMetroStationState::Dark;
	}
	else if (Runtime->CloseReasons.Num() > 0)
	{
		NewState = EMetroStationState::Closed;
	}

	if (NewState == Runtime->State)
	{
		return;
	}
	const EMetroStationState OldState = Runtime->State;
	Runtime->State = NewState;
	UE_LOG(LogMetro, Log, TEXT("[Network] Station %s: %s"), *StationId.ToString(), *UEnum::GetValueAsString(NewState));

	if (bAnnounce && !bQuiet && NewState == EMetroStationState::Dark && OldState == EMetroStationState::Open)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Station"), GetStationName(StationId));
		// Said on the rest of the network: that station's own speakers are dead.
		AnnounceText(MetroNetworkPrivate::Format(TEXT("Metro.Announce.StationDark"),
			LOCTEXT("StationDark", "{Station} station has lost power. Trains will not stop there."), Args), {}, NAME_None, MetroTags::Metro_Announcement_Incident);
	}

	Publish(MetroTags::Event_Metro_Station_Changed, StationId, NewState == EMetroStationState::Open ? 1.f : 0.f);
	NotifyLiveStations(StationId);
	OnStationChanged.Broadcast(StationId);
	OnNetworkChanged.Broadcast();
}

void UMetroNetworkSubsystem::NotifyLiveStations(FName StationId) const
{
	FMetroStationStatus Status;
	if (!GetStationStatus(StationId, Status))
	{
		return;
	}
	for (const TWeakObjectPtr<AMetroStation>& Entry : LoadedStations)
	{
		if (AMetroStation* Station = Entry.Get())
		{
			if (Station->StationId == StationId)
			{
				Station->HandleNetworkStateChanged(Status);
			}
		}
	}
}

void UMetroNetworkSubsystem::RegisterStation(AMetroStation* Station)
{
	if (!Station)
	{
		return;
	}
	LoadedStations.RemoveAll([](const TWeakObjectPtr<AMetroStation>& Entry) { return !Entry.IsValid(); });
	LoadedStations.AddUnique(Station);
	FMetroStationStatus Status;
	if (GetStationStatus(Station->StationId, Status))
	{
		Station->HandleNetworkStateChanged(Status);
	}
}

void UMetroNetworkSubsystem::UnregisterStation(AMetroStation* Station)
{
	LoadedStations.RemoveAll([Station](const TWeakObjectPtr<AMetroStation>& Entry) { return !Entry.IsValid() || Entry.Get() == Station; });
}

// --- Tracks -------------------------------------------------------------------------------------

FMetroSegmentStatus UMetroNetworkSubsystem::MakeSegmentStatus(const FMetroSegmentDef& Def) const
{
	FMetroSegmentStatus Status;
	Status.Id = Def.Id;
	Status.Line = Def.Line;
	Status.StationA = Def.StationA;
	Status.StationB = Def.StationB;
	Status.Zone = Def.Zone;
	Status.LockedHint = Def.LockedHint;
	if (const FSegmentRuntime* Runtime = SegmentStates.Find(Def.Id))
	{
		Status.State = Runtime->State;
		Status.CutReasons = Runtime->CutReasons.Array();
	}
	return Status;
}

TArray<FMetroSegmentStatus> UMetroNetworkSubsystem::GetSegments() const
{
	TArray<FMetroSegmentStatus> Result;
	if (Network)
	{
		for (const FMetroSegmentDef& Def : Network->Segments)
		{
			Result.Add(MakeSegmentStatus(Def));
		}
	}
	return Result;
}

bool UMetroNetworkSubsystem::GetSegmentStatus(FName SegmentId, FMetroSegmentStatus& OutStatus) const
{
	const FMetroSegmentDef* Def = Network ? Network->FindSegment(SegmentId) : nullptr;
	if (!Def)
	{
		return false;
	}
	OutStatus = MakeSegmentStatus(*Def);
	return true;
}

bool UMetroNetworkSubsystem::IsSegmentOpen(FName SegmentId) const
{
	const FSegmentRuntime* Runtime = SegmentStates.Find(SegmentId);
	return !Runtime || Runtime->State == EMetroSegmentState::Open;
}

FName UMetroNetworkSubsystem::FindSegmentBetween(FName LineId, FName StationA, FName StationB) const
{
	const FMetroSegmentDef* Def = Network ? Network->FindSegmentBetween(LineId, StationA, StationB) : nullptr;
	return Def ? Def->Id : NAME_None;
}

bool UMetroNetworkSubsystem::IsTrackOpen(FName LineId, FName StationA, FName StationB) const
{
	if (StationA.IsNone() || StationB.IsNone())
	{
		return true;
	}
	const FName Segment = FindSegmentBetween(LineId, StationA, StationB);
	return Segment.IsNone() || IsSegmentOpen(Segment);
}

FText UMetroNetworkSubsystem::GetSegmentName(FName SegmentId) const
{
	const FMetroSegmentDef* Def = Network ? Network->FindSegment(SegmentId) : nullptr;
	if (!Def)
	{
		return FText::FromName(SegmentId);
	}
	return FText::Format(LOCTEXT("SegmentName", "{0} - {1}"), GetStationName(Def->StationA), GetStationName(Def->StationB));
}

void UMetroNetworkSubsystem::SetSegmentCut(FName SegmentId, FName Reason, bool bCut)
{
	FSegmentRuntime* Runtime = SegmentStates.Find(SegmentId);
	if (!Runtime)
	{
		return;
	}
	const FName Key = Reason.IsNone() ? FName(TEXT("Default")) : Reason;
	const bool bChanged = bCut ? !Runtime->CutReasons.Contains(Key) : Runtime->CutReasons.Contains(Key);
	if (!bChanged)
	{
		return;
	}
	if (bCut)
	{
		Runtime->CutReasons.Add(Key);
	}
	else
	{
		Runtime->CutReasons.Remove(Key);
	}
	RefreshSegment(SegmentId);
}

void UMetroNetworkSubsystem::ClearCutReason(FName Reason)
{
	TArray<FName> Changed;
	for (TPair<FName, FSegmentRuntime>& Entry : SegmentStates)
	{
		if (Entry.Value.CutReasons.Remove(Reason) > 0)
		{
			Changed.Add(Entry.Key);
		}
	}
	for (const FName& Id : Changed)
	{
		RefreshSegment(Id);
	}
}

void UMetroNetworkSubsystem::DamageSegment(FName SegmentId)
{
	FSegmentRuntime* Runtime = SegmentStates.Find(SegmentId);
	const FMetroSegmentDef* Def = Network ? Network->FindSegment(SegmentId) : nullptr;
	if (!Runtime || !Def || Runtime->bDamaged)
	{
		return;
	}
	Runtime->bDamaged = true;
	if (!bQuiet)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("A"), GetStationName(Def->StationA));
		Args.Add(TEXT("B"), GetStationName(Def->StationB));
		AnnounceText(MetroNetworkPrivate::Format(TEXT("Metro.Announce.SegmentDamaged"),
			LOCTEXT("SegmentDamaged", "Track damage between {A} and {B}. Service suspended."), Args), {}, Def->Line, MetroTags::Metro_Announcement_Incident);
	}
	// Announced above with the reason: the generic "interrupted" line would repeat it.
	TGuardValue<bool> Quiet(bQuiet, true);
	RefreshSegment(SegmentId);
}

bool UMetroNetworkSubsystem::RepairSegment(FName SegmentId)
{
	FSegmentRuntime* Runtime = SegmentStates.Find(SegmentId);
	if (!Runtime || !Runtime->bDamaged)
	{
		return false;
	}
	Runtime->bDamaged = false;
	RefreshSegment(SegmentId);
	return true;
}

bool UMetroNetworkSubsystem::UnlockBranch(FGameplayTag BranchTag)
{
	if (!Network || !BranchTag.IsValid() || UnlockedBranches.Contains(BranchTag))
	{
		return false;
	}
	TArray<const FMetroSegmentDef*> Opened;
	for (const FMetroSegmentDef& Def : Network->Segments)
	{
		if (Def.BranchTag == BranchTag)
		{
			Opened.Add(&Def);
		}
	}
	if (Opened.Num() == 0)
	{
		// Not one of ours (an unlock event carries any shortcut tag).
		return false;
	}

	UnlockedBranches.Add(BranchTag);
	UE_LOG(LogMetro, Log, TEXT("[Network] Branch %s unlocked"), *BranchTag.ToString());
	Publish(MetroTags::Event_Metro_Branch_Unlocked, NAME_None, 1.f, BranchTag);
	OnBranchUnlocked.Broadcast(BranchTag);

	for (const FMetroSegmentDef* Def : Opened)
	{
		if (!bQuiet)
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("A"), GetStationName(Def->StationA));
			Args.Add(TEXT("B"), GetStationName(Def->StationB));
			AnnounceText(MetroNetworkPrivate::Format(TEXT("Metro.Announce.BranchUnlocked"),
				LOCTEXT("BranchUnlocked", "New connection open between {A} and {B}."), Args), {}, NAME_None, MetroTags::Metro_Announcement_Service);
		}
		TGuardValue<bool> Quiet(bQuiet, true);
		RefreshSegment(Def->Id);
	}
	return true;
}

bool UMetroNetworkSubsystem::IsBranchUnlocked(FGameplayTag BranchTag) const
{
	return !BranchTag.IsValid() || UnlockedBranches.Contains(BranchTag);
}

void UMetroNetworkSubsystem::RefreshSegment(FName SegmentId, bool bAnnounce)
{
	FSegmentRuntime* Runtime = SegmentStates.Find(SegmentId);
	const FMetroSegmentDef* Def = Network ? Network->FindSegment(SegmentId) : nullptr;
	if (!Runtime || !Def)
	{
		return;
	}

	EMetroSegmentState NewState = EMetroSegmentState::Open;
	if (!IsBranchUnlocked(Def->BranchTag))
	{
		NewState = EMetroSegmentState::Locked;
	}
	else if (Runtime->bDamaged)
	{
		NewState = EMetroSegmentState::Damaged;
	}
	else if (Runtime->CutReasons.Num() > 0)
	{
		NewState = EMetroSegmentState::Cut;
	}

	if (NewState == Runtime->State)
	{
		return;
	}
	const EMetroSegmentState OldState = Runtime->State;
	Runtime->State = NewState;
	UE_LOG(LogMetro, Log, TEXT("[Network] Track %s: %s"), *SegmentId.ToString(), *UEnum::GetValueAsString(NewState));

	// "Interrupted" / "resumed" for cuts and repairs; locks and damage say their own line.
	if (bAnnounce && !bQuiet && OldState != EMetroSegmentState::Locked)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("A"), GetStationName(Def->StationA));
		Args.Add(TEXT("B"), GetStationName(Def->StationB));
		if (NewState == EMetroSegmentState::Open)
		{
			AnnounceText(MetroNetworkPrivate::Format(TEXT("Metro.Announce.SegmentOpened"),
				LOCTEXT("SegmentOpened", "Service resumed between {A} and {B}."), Args), {}, Def->Line, MetroTags::Metro_Announcement_Service);
		}
		else if (OldState == EMetroSegmentState::Open)
		{
			AnnounceText(MetroNetworkPrivate::Format(TEXT("Metro.Announce.SegmentClosed"),
				LOCTEXT("SegmentClosed", "Service interrupted between {A} and {B}."), Args), {}, Def->Line, MetroTags::Metro_Announcement_Incident);
		}
	}

	Publish(MetroTags::Event_Metro_Segment_Changed, SegmentId, NewState == EMetroSegmentState::Open ? 1.f : 0.f, Def->Zone);
	OnSegmentChanged.Broadcast(SegmentId);
	OnNetworkChanged.Broadcast();
}

// --- Trains -------------------------------------------------------------------------------------

FMetroTrainStatus UMetroNetworkSubsystem::MakeTrainStatus(const FMetroTrainDef& Def) const
{
	FMetroTrainStatus Status;
	Status.Id = Def.Id;
	Status.Name = Def.Name.IsEmpty() ? FText::FromName(Def.Id) : Def.Name;
	Status.Line = Def.Line;
	if (const FTrainRuntime* Runtime = TrainStates.Find(Def.Id))
	{
		Status.bBrokenDown = Runtime->bBrokenDown;
		Status.BrokenOnSegment = Runtime->BrokenOnSegment;
		Status.RepairProgress01 = Runtime->RepairProgress01;
	}
	Status.bLoaded = FindLoadedTrain(Def.Id) != nullptr;
	return Status;
}

TArray<FMetroTrainStatus> UMetroNetworkSubsystem::GetTrains() const
{
	TArray<FMetroTrainStatus> Result;
	if (Network)
	{
		for (const FMetroTrainDef& Def : Network->Trains)
		{
			Result.Add(MakeTrainStatus(Def));
		}
	}
	return Result;
}

bool UMetroNetworkSubsystem::GetTrainStatus(FName TrainId, FMetroTrainStatus& OutStatus) const
{
	const FMetroTrainDef* Def = Network ? Network->FindTrain(TrainId) : nullptr;
	if (!Def)
	{
		return false;
	}
	OutStatus = MakeTrainStatus(*Def);
	return true;
}

bool UMetroNetworkSubsystem::IsTrainBrokenDown(FName TrainId) const
{
	const FTrainRuntime* Runtime = TrainStates.Find(TrainId);
	return Runtime && Runtime->bBrokenDown;
}

bool UMetroNetworkSubsystem::BreakDownTrain(FName TrainId, FName SegmentId)
{
	FTrainRuntime* Runtime = TrainStates.Find(TrainId);
	const FMetroTrainDef* Def = Network ? Network->FindTrain(TrainId) : nullptr;
	if (!Runtime || !Def || Runtime->bBrokenDown)
	{
		return false;
	}

	// Where: the given track, else the leg the loaded train is on, else a random track of its line.
	if (SegmentId.IsNone())
	{
		if (const USplineFollowerComponent* Live = FindLoadedTrain(TrainId))
		{
			FName From;
			FName To;
			Live->GetCurrentLeg(From, To);
			SegmentId = FindSegmentBetween(Def->Line, From, To);
		}
		else
		{
			TArray<FName> LineSegments;
			for (const FMetroSegmentDef& Segment : Network->Segments)
			{
				if (Segment.Line == Def->Line && IsSegmentOpen(Segment.Id))
				{
					LineSegments.Add(Segment.Id);
				}
			}
			if (LineSegments.Num() > 0)
			{
				SegmentId = LineSegments[NextRandom().RandRange(0, LineSegments.Num() - 1)];
			}
		}
	}

	Runtime->bBrokenDown = true;
	Runtime->BrokenOnSegment = SegmentId;
	Runtime->RepairProgress01 = 0.f;
	UE_LOG(LogMetro, Log, TEXT("[Network] Train %s broke down on %s"), *TrainId.ToString(), *SegmentId.ToString());

	const FMetroSegmentDef* Segment = Network->FindSegment(SegmentId);
	if (!bQuiet)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Train"), Def->Name.IsEmpty() ? FText::FromName(TrainId) : Def->Name);
		Args.Add(TEXT("A"), Segment ? GetStationName(Segment->StationA) : FText::GetEmpty());
		Args.Add(TEXT("B"), Segment ? GetStationName(Segment->StationB) : FText::GetEmpty());
		AnnounceText(MetroNetworkPrivate::Format(TEXT("Metro.Announce.TrainBroken"),
			LOCTEXT("TrainBroken", "{Train} is stopped between {A} and {B}. Expect delays."), Args), {}, Def->Line, MetroTags::Metro_Announcement_Incident);
	}

	USplineFollowerComponent* Live = FindLoadedTrain(TrainId);
	Publish(MetroTags::Event_Metro_Train_BrokenDown, TrainId, 1.f, Segment ? Segment->Zone : FGameplayTag(), Live ? Live->GetOwner() : nullptr);
	PushTrainStateToActor(TrainId);
	NotifyTrain(TrainId);
	return true;
}

bool UMetroNetworkSubsystem::RepairTrain(FName TrainId, AActor* Instigator)
{
	FTrainRuntime* Runtime = TrainStates.Find(TrainId);
	const FMetroTrainDef* Def = Network ? Network->FindTrain(TrainId) : nullptr;
	if (!Runtime || !Def || !Runtime->bBrokenDown)
	{
		return false;
	}
	Runtime->bBrokenDown = false;
	Runtime->BrokenOnSegment = NAME_None;
	Runtime->RepairProgress01 = 0.f;
	UE_LOG(LogMetro, Log, TEXT("[Network] Train %s repaired"), *TrainId.ToString());

	if (!bQuiet)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Train"), Def->Name.IsEmpty() ? FText::FromName(TrainId) : Def->Name);
		AnnounceText(MetroNetworkPrivate::Format(TEXT("Metro.Announce.TrainRepaired"),
			LOCTEXT("TrainRepaired", "{Train} is running again."), Args), {}, Def->Line, MetroTags::Metro_Announcement_Service);
	}
	Publish(MetroTags::Event_Metro_Train_Repaired, TrainId, 1.f, FGameplayTag(), Instigator);
	PushTrainStateToActor(TrainId);
	NotifyTrain(TrainId);
	return true;
}

float UMetroNetworkSubsystem::AddRepairProgress(FName TrainId, float Delta01, AActor* Instigator)
{
	FTrainRuntime* Runtime = TrainStates.Find(TrainId);
	if (!Runtime || !Runtime->bBrokenDown)
	{
		return 0.f;
	}
	Runtime->RepairProgress01 = FMath::Clamp(Runtime->RepairProgress01 + Delta01, 0.f, 1.f);
	if (Runtime->RepairProgress01 >= 1.f)
	{
		RepairTrain(TrainId, Instigator);
		return 1.f;
	}
	return Runtime->RepairProgress01;
}

void UMetroNetworkSubsystem::RegisterTrain(USplineFollowerComponent* Train)
{
	if (!Train || Train->TrainId.IsNone())
	{
		return;
	}
	LoadedTrains.Add(Train->TrainId, Train);
	PushTrainStateToActor(Train->TrainId);
	NotifyTrain(Train->TrainId);
}

void UMetroNetworkSubsystem::UnregisterTrain(USplineFollowerComponent* Train)
{
	if (!Train)
	{
		return;
	}
	const TWeakObjectPtr<USplineFollowerComponent>* Entry = LoadedTrains.Find(Train->TrainId);
	if (Entry && (!Entry->IsValid() || Entry->Get() == Train))
	{
		LoadedTrains.Remove(Train->TrainId);
	}
}

USplineFollowerComponent* UMetroNetworkSubsystem::FindLoadedTrain(FName TrainId) const
{
	const TWeakObjectPtr<USplineFollowerComponent>* Entry = LoadedTrains.Find(TrainId);
	return Entry ? Entry->Get() : nullptr;
}

void UMetroNetworkSubsystem::PushTrainStateToActor(FName TrainId) const
{
	if (USplineFollowerComponent* Live = FindLoadedTrain(TrainId))
	{
		Live->SetBrokenDown(IsTrainBrokenDown(TrainId));
	}
}

void UMetroNetworkSubsystem::NotifyTrain(FName TrainId)
{
	OnTrainChanged.Broadcast(TrainId);
	OnNetworkChanged.Broadcast();
}

void UMetroNetworkSubsystem::HandleHourChanged(int32 NewHour, int32 Day)
{
	if (!Network)
	{
		return;
	}
	const float Multiplier = GetDefault<UMetroSettings>()->BreakdownChanceMultiplier;
	if (Multiplier <= 0.f)
	{
		return;
	}
	for (const FMetroTrainDef& Def : Network->Trains)
	{
		if (IsTrainBrokenDown(Def.Id) || Def.BreakdownChancePerHour <= 0.f)
		{
			continue;
		}
		// A train that cannot run anyway (held line, stopped) wears nothing: only moving trains,
		// or unloaded ones whose line has an open track.
		if (const USplineFollowerComponent* Live = FindLoadedTrain(Def.Id))
		{
			const ESplineFollowerState State = Live->GetState();
			const bool bMoving = State == ESplineFollowerState::Accelerating || State == ESplineFollowerState::Cruising || State == ESplineFollowerState::Braking;
			if (!bMoving || Live->IsHeld())
			{
				continue;
			}
		}
		if (NextRandom().FRand() < Def.BreakdownChancePerHour * Multiplier)
		{
			BreakDownTrain(Def.Id);
		}
	}
}

FRandomStream UMetroNetworkSubsystem::NextRandom()
{
	return FRandomStream(HashCombine(GetTypeHash(RandomSeed), GetTypeHash(++RandomCounter)));
}

// --- Routes -------------------------------------------------------------------------------------

FMetroRoute UMetroNetworkSubsystem::FindRoute(FName FromStation, FName ToStation) const
{
	FMetroRoute Route;
	if (!Network || !IsStationOpen(FromStation) || !IsStationOpen(ToStation)
		|| !Network->FindStation(FromStation) || !Network->FindStation(ToStation))
	{
		return Route;
	}
	if (FromStation == ToStation)
	{
		Route.bFound = true;
		Route.Stations.Add(FromStation);
		return Route;
	}

	// Dijkstra over open tracks, weighted by ride minutes (networks are small: a linear scan is fine).
	TMap<FName, float> Best;
	TMap<FName, TPair<FName, FName>> Previous; // station -> (previous station, segment)
	TSet<FName> Done;
	Best.Add(FromStation, 0.f);
	while (true)
	{
		FName Current;
		float CurrentCost = TNumericLimits<float>::Max();
		for (const TPair<FName, float>& Entry : Best)
		{
			if (!Done.Contains(Entry.Key) && Entry.Value < CurrentCost)
			{
				Current = Entry.Key;
				CurrentCost = Entry.Value;
			}
		}
		if (Current.IsNone() || Current == ToStation)
		{
			break;
		}
		Done.Add(Current);
		for (const FMetroSegmentDef& Segment : Network->Segments)
		{
			if (!IsSegmentOpen(Segment.Id) || (Segment.StationA != Current && Segment.StationB != Current))
			{
				continue;
			}
			const FName Other = Segment.StationA == Current ? Segment.StationB : Segment.StationA;
			const float Cost = CurrentCost + FMath::Max(0.f, Segment.RideMinutes);
			const float* Known = Best.Find(Other);
			if (!Known || Cost < *Known)
			{
				Best.Add(Other, Cost);
				Previous.Add(Other, TPair<FName, FName>(Current, Segment.Id));
			}
		}
	}

	const float* Total = Best.Find(ToStation);
	if (!Total)
	{
		return Route;
	}
	Route.bFound = true;
	Route.RideMinutes = *Total;
	for (FName Station = ToStation; ; )
	{
		Route.Stations.Insert(Station, 0);
		const TPair<FName, FName>* Step = Previous.Find(Station);
		if (!Step)
		{
			break;
		}
		Route.Segments.Insert(Step->Value, 0);
		Station = Step->Key;
	}
	return Route;
}

FMetroRoute UMetroNetworkSubsystem::FindRouteBetweenZones(FGameplayTag FromZone, FGameplayTag ToZone) const
{
	return FindRoute(FindStationForZone(FromZone), FindStationForZone(ToZone));
}

// --- Announcements ------------------------------------------------------------------------------

void UMetroNetworkSubsystem::Announce(const FMetroAnnouncement& Announcement)
{
	UE_LOG(LogMetro, Log, TEXT("[Network] Announcement: %s"), *Announcement.Text.ToString());
	OnAnnouncement.Broadcast(Announcement);

	// Loaded stations it concerns play it (when they have power).
	const TArray<FName> LineStations = GetStationsOfLine(Announcement.Line);
	for (const TWeakObjectPtr<AMetroStation>& Entry : LoadedStations)
	{
		AMetroStation* Station = Entry.Get();
		if (Station && Announcement.ConcernsStation(Station->StationId, LineStations))
		{
			const FStationRuntime* Runtime = StationStates.Find(Station->StationId);
			Station->HandleAnnouncement(Announcement, !Runtime || Runtime->bPowered);
		}
	}

	UGameInstance* GI = GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	FEventContext Context;
	Context.Name = Announcement.Stations.Num() > 0 ? Announcement.Stations[0] : NAME_None;
	Context.Payload = Announcement.Voice.LoadSynchronous();
	if (Announcement.Kind.IsValid())
	{
		Context.AdditionalTags.AddTag(Announcement.Kind);
	}
	if (const UWorld* World = GI->GetWorld())
	{
		Context.WorldTimeSeconds = World->GetTimeSeconds();
	}
	Context.EventTag = MetroTags::Event_Metro_Announcement;
	Bus->Broadcast(MetroTags::Event_Metro_Announcement, Context);

	const FGameplayTag Mirror = GetDefault<UMetroSettings>()->AnnouncementMirrorTag;
	// A mirror broadcast without a voice would make speakers play nothing: only voiced lines go.
	if (Mirror.IsValid() && Context.Payload.IsValid())
	{
		Context.EventTag = Mirror;
		Bus->Broadcast(Mirror, Context);
	}
}

void UMetroNetworkSubsystem::AnnounceText(const FText& Text, const TArray<FName>& Stations, FName Line, FGameplayTag Kind)
{
	if (bQuiet || !GetDefault<UMetroSettings>()->bAutomaticAnnouncements)
	{
		return;
	}
	FMetroAnnouncement Announcement;
	Announcement.Text = Text;
	Announcement.Stations = Stations;
	Announcement.Line = Line;
	Announcement.Kind = Kind;
	Announce(Announcement);
}

void UMetroNetworkSubsystem::AnnounceArrival(FName LineId, FName StationId)
{
	if (!GetDefault<UMetroSettings>()->bAnnounceArrivals || StationId.IsNone())
	{
		return;
	}
	const FMetroLineDef* Line = Network ? Network->FindLine(LineId) : nullptr;
	const FMetroStationDef* Station = Network ? Network->FindStation(StationId) : nullptr;

	FFormatNamedArguments Args;
	Args.Add(TEXT("Line"), Line ? Line->Name : FText::FromName(LineId));
	Args.Add(TEXT("Station"), GetStationName(StationId));

	FMetroAnnouncement Announcement;
	Announcement.Text = MetroNetworkPrivate::Format(TEXT("Metro.Announce.Arrival"), LOCTEXT("Arrival", "{Line}: {Station}."), Args);
	Announcement.Stations.Add(StationId);
	Announcement.Kind = MetroTags::Metro_Announcement_Arrival;
	if (Station)
	{
		Announcement.Voice = Station->ArrivalVoice;
	}
	Announce(Announcement);
}

void UMetroNetworkSubsystem::Publish(FGameplayTag EventTag, FName Name, float Magnitude, FGameplayTag Extra, AActor* Sender) const
{
	UGameInstance* GI = GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, Sender);
	Context.Name = Name;
	Context.Magnitude = Magnitude;
	if (Extra.IsValid())
	{
		Context.AdditionalTags.AddTag(Extra);
	}
	Bus->Broadcast(EventTag, Context);
}

// --- Save ---------------------------------------------------------------------------------------

FInstancedStruct UMetroNetworkSubsystem::CaptureState_Implementation() const
{
	FMetroNetworkSaveData Data;
	Data.RandomSeed = RandomSeed;
	for (const TPair<FName, FStationRuntime>& Entry : StationStates)
	{
		if (Entry.Value.bRestored)
		{
			Data.RestoredStations.Add(Entry.Key);
		}
	}
	Data.UnlockedBranches = UnlockedBranches.Array();
	for (const TPair<FName, FSegmentRuntime>& Entry : SegmentStates)
	{
		if (Entry.Value.bDamaged)
		{
			Data.DamagedSegments.Add(Entry.Key);
		}
	}
	for (const TPair<FName, FTrainRuntime>& Entry : TrainStates)
	{
		if (Entry.Value.bBrokenDown)
		{
			Data.BrokenTrains.Add(Entry.Key);
			Data.BrokenTrainSegments.Add(Entry.Value.BrokenOnSegment);
			Data.BrokenTrainProgress.Add(Entry.Value.RepairProgress01);
		}
	}
	return FInstancedStruct::Make(Data);
}

void UMetroNetworkSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FMetroNetworkSaveData* Data = InState.GetPtr<FMetroNetworkSaveData>();
	if (!Data)
	{
		return;
	}

	TGuardValue<bool> Quiet(bQuiet, true);
	RandomSeed = Data->RandomSeed;
	RandomCounter = 0;
	UnlockedBranches = TSet<FGameplayTag>(Data->UnlockedBranches);

	// Power and cut reasons come from bridges: kept. Saved things are replaced.
	if (Network)
	{
		for (const FMetroStationDef& Def : Network->Stations)
		{
			FStationRuntime& Runtime = StationStates.FindOrAdd(Def.Id);
			Runtime.bRestored = !Def.bStartsDormant || Data->RestoredStations.Contains(Def.Id);
		}
	}
	for (TPair<FName, FSegmentRuntime>& Entry : SegmentStates)
	{
		Entry.Value.bDamaged = Data->DamagedSegments.Contains(Entry.Key);
	}
	for (TPair<FName, FTrainRuntime>& Entry : TrainStates)
	{
		const int32 Index = Data->BrokenTrains.IndexOfByKey(Entry.Key);
		Entry.Value.bBrokenDown = Index != INDEX_NONE;
		Entry.Value.BrokenOnSegment = Data->BrokenTrainSegments.IsValidIndex(Index) ? Data->BrokenTrainSegments[Index] : NAME_None;
		Entry.Value.RepairProgress01 = Data->BrokenTrainProgress.IsValidIndex(Index) ? Data->BrokenTrainProgress[Index] : 0.f;
	}

	BuildRuntime();
	for (const TPair<FName, TWeakObjectPtr<USplineFollowerComponent>>& Entry : LoadedTrains)
	{
		PushTrainStateToActor(Entry.Key);
	}
	OnNetworkRestored.Broadcast();
	OnNetworkChanged.Broadcast();
}

// --- Console ------------------------------------------------------------------------------------

namespace MetroConsole
{
	static UMetroNetworkSubsystem* GetNetworkSubsystem(UWorld* World)
	{
		const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		return GI ? GI->GetSubsystem<UMetroNetworkSubsystem>() : nullptr;
	}

	static FName ArgName(const TArray<FString>& Args, int32 Index)
	{
		return Args.IsValidIndex(Index) ? FName(*Args[Index]) : NAME_None;
	}

	static FAutoConsoleCommandWithWorldAndArgs ListCommand(
		TEXT("metro.list"),
		TEXT("Lists the metro network: stations, tracks, trains and their state."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UMetroNetworkSubsystem* Metro = GetNetworkSubsystem(World);
			if (!Metro || !Metro->GetNetwork())
			{
				UE_LOG(LogMetro, Display, TEXT("No metro network (Project Settings > Game > Metro)."));
				return;
			}
			for (const FMetroStationStatus& Station : Metro->GetStations())
			{
				UE_LOG(LogMetro, Display, TEXT("Station %s  [%s]  zone %s  powered %d"), *Station.Id.ToString(),
					*UEnum::GetValueAsString(Station.State), *Station.Zone.ToString(), Station.bPowered ? 1 : 0);
			}
			for (const FMetroSegmentStatus& Segment : Metro->GetSegments())
			{
				UE_LOG(LogMetro, Display, TEXT("Track %s  %s-%s  [%s]  %s"), *Segment.Id.ToString(), *Segment.StationA.ToString(),
					*Segment.StationB.ToString(), *UEnum::GetValueAsString(Segment.State),
					*FString::JoinBy(Segment.CutReasons, TEXT(","), [](const FName& Name) { return Name.ToString(); }));
			}
			for (const FMetroTrainStatus& Train : Metro->GetTrains())
			{
				UE_LOG(LogMetro, Display, TEXT("Train %s  line %s  broken %d (%s, %.0f%%)  loaded %d"), *Train.Id.ToString(), *Train.Line.ToString(),
					Train.bBrokenDown ? 1 : 0, *Train.BrokenOnSegment.ToString(), Train.RepairProgress01 * 100.f, Train.bLoaded ? 1 : 0);
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs RestoreCommand(
		TEXT("metro.restore"),
		TEXT("metro.restore <Station>: restarts a dormant station."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UMetroNetworkSubsystem* Metro = GetNetworkSubsystem(World))
			{
				FText Reason;
				if (!Metro->RestoreStation(ArgName(Args, 0), nullptr, Reason))
				{
					UE_LOG(LogMetro, Display, TEXT("%s"), *Reason.ToString());
				}
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs PowerCommand(
		TEXT("metro.power"),
		TEXT("metro.power <Station> <0|1>: cuts or gives back a station's power (bridges normally do it)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UMetroNetworkSubsystem* Metro = GetNetworkSubsystem(World))
			{
				Metro->SetStationPowered(ArgName(Args, 0), !Args.IsValidIndex(1) || FCString::Atoi(*Args[1]) != 0);
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs CutCommand(
		TEXT("metro.cut"),
		TEXT("metro.cut <Track>: cuts a track (reason Console)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UMetroNetworkSubsystem* Metro = GetNetworkSubsystem(World))
			{
				Metro->SetSegmentCut(ArgName(Args, 0), TEXT("Console"), true);
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs UncutCommand(
		TEXT("metro.uncut"),
		TEXT("metro.uncut [Track]: lifts the console cuts (of one track, or all)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UMetroNetworkSubsystem* Metro = GetNetworkSubsystem(World))
			{
				if (Args.IsValidIndex(0))
				{
					Metro->SetSegmentCut(ArgName(Args, 0), TEXT("Console"), false);
				}
				else
				{
					Metro->ClearCutReason(TEXT("Console"));
				}
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs DamageCommand(
		TEXT("metro.damage"),
		TEXT("metro.damage <Track>: damages a track (closed until repaired)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UMetroNetworkSubsystem* Metro = GetNetworkSubsystem(World))
			{
				Metro->DamageSegment(ArgName(Args, 0));
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs RepairCommand(
		TEXT("metro.repair"),
		TEXT("metro.repair <Train|Track>: repairs a broken train or a damaged track."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UMetroNetworkSubsystem* Metro = GetNetworkSubsystem(World))
			{
				if (!Metro->RepairTrain(ArgName(Args, 0)))
				{
					Metro->RepairSegment(ArgName(Args, 0));
				}
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs BreakCommand(
		TEXT("metro.break"),
		TEXT("metro.break <Train> [Track]: breaks a train down."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UMetroNetworkSubsystem* Metro = GetNetworkSubsystem(World))
			{
				Metro->BreakDownTrain(ArgName(Args, 0), ArgName(Args, 1));
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs UnlockCommand(
		TEXT("metro.unlock"),
		TEXT("metro.unlock <BranchTag>: opens a branch for good."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UMetroNetworkSubsystem* Metro = GetNetworkSubsystem(World);
			if (Metro && Args.IsValidIndex(0))
			{
				Metro->UnlockBranch(FGameplayTag::RequestGameplayTag(FName(*Args[0]), false));
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs RouteCommand(
		TEXT("metro.route"),
		TEXT("metro.route <FromStation> <ToStation>: prints the shortest open route."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UMetroNetworkSubsystem* Metro = GetNetworkSubsystem(World))
			{
				const FMetroRoute Route = Metro->FindRoute(ArgName(Args, 0), ArgName(Args, 1));
				UE_LOG(LogMetro, Display, TEXT("Route found %d, %.1f min: %s"), Route.bFound ? 1 : 0, Route.RideMinutes,
					*FString::JoinBy(Route.Stations, TEXT(" > "), [](const FName& Name) { return Name.ToString(); }));
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs AnnounceCommand(
		TEXT("metro.announce"),
		TEXT("metro.announce <text>: says something on every station speaker."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UMetroNetworkSubsystem* Metro = GetNetworkSubsystem(World))
			{
				FMetroAnnouncement Announcement;
				Announcement.Text = FText::FromString(FString::Join(Args, TEXT(" ")));
				Announcement.Kind = MetroTags::Metro_Announcement_Service;
				Metro->Announce(Announcement);
			}
		}));
}

#undef LOCTEXT_NAMESPACE
