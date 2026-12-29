#include "DispatchMissionBridge.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "DispatchMissionSettings.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "StructUtils/InstancedStruct.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"
#include "ZoneResourceSubsystem.h"

#define LOCTEXT_NAMESPACE "DispatchMissionBridge"

namespace DispatchMissionBridgePrivate
{
	constexpr float RefreshInterval = 0.5f;
	static const FName NoteSource(TEXT("Dispatch"));

	static bool Overlap(const FGameplayTag& A, const FGameplayTag& B)
	{
		return A.IsValid() && B.IsValid() && (A.MatchesTag(B) || B.MatchesTag(A));
	}
}

// ---------------------------------------------------------------------------------------------
// Service

bool UDispatchFieldService::CanTakeOffer_Implementation(const FDispatchMissionOffer& Offer, FText& OutReason)
{
	const UDispatchMissionBridge* Target = Bridge.Get();
	return Target && Target->CanTakeOffer(Offer, OutReason);
}

bool UDispatchFieldService::TakeOffer_Implementation(const FDispatchMissionOffer& Offer, FText& OutMessage)
{
	UDispatchMissionBridge* Target = Bridge.Get();
	return Target && Target->TakeOffer(Offer, OutMessage);
}

// ---------------------------------------------------------------------------------------------
// Lifecycle

bool UDispatchMissionBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UDispatchMissionBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this);
	UMissionRunSubsystem* Missions = GetMissions();
	if (!Dispatch || !Missions)
	{
		return;
	}
	// Owned by the Dispatch, which outlives this level.
	Service = NewObject<UDispatchFieldService>(Dispatch);
	Service->Bridge = this;
	Dispatch->SetPlayerService(Service);

	Dispatch->OnOfferAccepted.AddDynamic(this, &UDispatchMissionBridge::HandleOfferAccepted);
	Dispatch->OnMissionFinished.AddDynamic(this, &UDispatchMissionBridge::HandleTeamBack);
	Dispatch->OnPlayerDeposited.AddDynamic(this, &UDispatchMissionBridge::HandlePlayerDeposited);
	Missions->OnMissionStateChanged.AddDynamic(this, &UDispatchMissionBridge::HandleMissionStateChanged);
	InWorld.GetTimerManager().SetTimer(RefreshTimer, this, &UDispatchMissionBridge::Refresh, DispatchMissionBridgePrivate::RefreshInterval, true);
}

void UDispatchMissionBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	if (UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this))
	{
		Dispatch->OnOfferAccepted.RemoveDynamic(this, &UDispatchMissionBridge::HandleOfferAccepted);
		Dispatch->OnMissionFinished.RemoveDynamic(this, &UDispatchMissionBridge::HandleTeamBack);
		Dispatch->OnPlayerDeposited.RemoveDynamic(this, &UDispatchMissionBridge::HandlePlayerDeposited);
		if (Service && Dispatch->GetPlayerService() == Service)
		{
			Dispatch->SetPlayerService(nullptr);
		}
	}
	if (UMissionRunSubsystem* Missions = GetMissions())
	{
		Missions->OnMissionStateChanged.RemoveDynamic(this, &UDispatchMissionBridge::HandleMissionStateChanged);
	}
	Service = nullptr;
	Super::Deinitialize();
}

UMissionRunSubsystem* UDispatchMissionBridge::GetMissions() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
}

// ---------------------------------------------------------------------------------------------
// Same problem

bool UDispatchMissionBridge::IsSameProblem(const UDispatchMissionDefinition* TeamMission, const FGameplayTag& Zone, const UMissionDefinition* Mission)
{
	if (!TeamMission || !Mission || !Mission->LinkedIncidentTag.IsValid())
	{
		return false;
	}
	if (Mission->LinkedZone.IsValid() && !DispatchMissionBridgePrivate::Overlap(Mission->LinkedZone, Zone))
	{
		return false;
	}
	const FSoftObjectPath TeamPath(TeamMission);
	for (const FDispatchSameProblem& Problem : GetDefault<UDispatchMissionSettings>()->SameProblems)
	{
		if (Problem.IncidentTag.IsValid() && Problem.TeamMission.ToSoftObjectPath() == TeamPath && Mission->LinkedIncidentTag.MatchesTag(Problem.IncidentTag))
		{
			return true;
		}
	}
	return false;
}

UMissionDefinition* UDispatchMissionBridge::FindSameProblem(const UDispatchMissionDefinition* TeamMission, const FGameplayTag& Zone) const
{
	const UMissionRunSubsystem* Missions = GetMissions();
	if (!Missions)
	{
		return nullptr;
	}
	UMissionDefinition* Running = Missions->IsMissionRunning() ? Missions->GetActiveMission() : nullptr;
	if (IsSameProblem(TeamMission, Zone, Running))
	{
		return Running;
	}
	for (UMissionDefinition* Offered : Missions->GetOfferedMissions())
	{
		if (IsSameProblem(TeamMission, Zone, Offered))
		{
			return Offered;
		}
	}
	return nullptr;
}

TArray<FGuid> UDispatchMissionBridge::FindTeamsOn(const UMissionDefinition* Mission) const
{
	TArray<FGuid> Teams;
	if (const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this))
	{
		for (const FDispatchActiveMission& Team : Dispatch->GetActiveMissions())
		{
			if (!Team.IsFinished() && IsSameProblem(Team.definition, Team.target.Zone, Mission))
			{
				Teams.Add(Team.missionId);
			}
		}
	}
	return Teams;
}

void UDispatchMissionBridge::HandleOfferAccepted(const FGuid& /*OfferId*/, const FGuid& MissionId)
{
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this);
	UMissionRunSubsystem* Missions = GetMissions();
	FDispatchActiveMission Team;
	if (!Dispatch || !Missions || !GetDefault<UDispatchMissionSettings>()->bSetAsideWhenTeamSent || !Dispatch->TryGetActiveMission(MissionId, Team))
	{
		return;
	}
	// Already out there: the player keeps going, whoever is first fixes it.
	if (Missions->GetState() == EMissionRunState::Ready && IsSameProblem(Team.definition, Team.target.Zone, Missions->GetActiveMission()))
	{
		Missions->PostponeMission();
	}
	Refresh();
}

void UDispatchMissionBridge::HandleTeamBack(const FDispatchMissionReport& Report)
{
	UMissionRunSubsystem* Missions = GetMissions();
	if (!Missions || Report.Outcome == EDispatchMissionOutcome::Success || Missions->IsMissionRunning()
		|| !GetDefault<UDispatchMissionSettings>()->bGiveBackWhenTeamFails)
	{
		return;
	}
	UMissionDefinition* Mission = FindSameProblem(Report.Definition.LoadSynchronous(), Report.Target.Zone);
	if (Mission && Missions->IsMissionOffered(Mission) && FindTeamsOn(Mission).Num() == 0)
	{
		Missions->SetMissionNote(Mission, DispatchMissionBridgePrivate::NoteSource, FText::GetEmpty(), {});
		Missions->StartMission(Mission);
	}
}

void UDispatchMissionBridge::HandleMissionStateChanged(UMissionDefinition* Mission, EMissionRunState NewState)
{
	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this);
	if (!Dispatch || !Mission || NewState != EMissionRunState::Returning)
	{
		return;
	}
	// The player did it: the team on the same job has nothing left to do.
	for (const FGuid& TeamId : FindTeamsOn(Mission))
	{
		FDispatchActiveMission Team;
		if (!Dispatch->TryGetActiveMission(TeamId, Team) || !Dispatch->FinishWorkEarly(TeamId))
		{
			continue;
		}
		const FName Speaker = Team.activeAgentIds.Num() > 0 ? Team.activeAgentIds[0] : NAME_None;
		FFormatNamedArguments Args;
		Args.Add(TEXT("Agent"), Dispatch->GetAgentDisplayName(Speaker));
		Args.Add(TEXT("Zone"), Team.target.ZoneName);
		Dispatch->AddLog(TeamId, Speaker, FText::Format(GameText::Get(TEXT("DispatchMission.Radio.AlreadyDone"),
			LOCTEXT("Radio.AlreadyDone", "{Agent}: Someone fixed it before us. That was you? We're heading back.")), Args), DispatchTags::Log_Report);
	}
}

// ---------------------------------------------------------------------------------------------
// In person

UDispatchFieldMission* UDispatchMissionBridge::GetFieldMission() const
{
	const UMissionRunSubsystem* Missions = GetMissions();
	return Missions && Missions->IsMissionRunning() ? Cast<UDispatchFieldMission>(Missions->GetActiveMission()) : nullptr;
}

bool UDispatchMissionBridge::IsFieldJob(const FDispatchMissionOffer& Offer) const
{
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this);
	const UDispatchMissionSettings* Settings = GetDefault<UDispatchMissionSettings>();
	if (!Dispatch || !Offer.definition || !Offer.target.Zone.IsValid())
	{
		return false;
	}
	if (Offer.target.Resource.IsValid())
	{
		UDispatchLoadoutService* Loadout = Dispatch->GetLoadoutService();
		return Settings->bCanFetchSupplies && Loadout && Loadout->SupportsPlayerItems();
	}
	return Settings->bCanScout && Offer.definition->missionType.MatchesTag(DispatchTags::Mission_Explore);
}

bool UDispatchMissionBridge::CanTakeOffer(const FDispatchMissionOffer& Offer, FText& OutReason) const
{
	OutReason = FText::GetEmpty();
	const UMissionRunSubsystem* Missions = GetMissions();
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this);
	if (!Missions || !Dispatch)
	{
		return false;
	}
	const UMissionDefinition* Same = FindSameProblem(Offer.definition, Offer.target.Zone);
	if (!Same && !IsFieldJob(Offer))
	{
		return false; // a job for a team
	}
	if (Same && Missions->IsMissionRunning() && Missions->GetActiveMission() == Same)
	{
		OutReason = GameText::Get(TEXT("DispatchMission.Why.AlreadyYours"), LOCTEXT("AlreadyYours", "You are already on it."));
		return false;
	}
	if (Missions->IsMissionRunning() && Missions->GetState() != EMissionRunState::Ready)
	{
		OutReason = GameText::Get(TEXT("DispatchMission.Why.Busy"), LOCTEXT("Busy", "Finish your own mission first, or put it off."));
		return false;
	}
	FVector Unused;
	UDispatchZoneService* Zones = Dispatch->GetZoneService();
	if (!Same && !(Zones && Zones->GetZoneWorldLocation(Offer.target.Zone, Unused)))
	{
		OutReason = GameText::Get(TEXT("DispatchMission.Why.NoWay"), LOCTEXT("NoWay", "No way there from here. Only the crew knows the ducts."));
		return false;
	}
	return true;
}

bool UDispatchMissionBridge::TakeOffer(const FDispatchMissionOffer& Offer, FText& OutMessage)
{
	UMissionRunSubsystem* Missions = GetMissions();
	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this);
	if (!CanTakeOffer(Offer, OutMessage) || !Missions || !Dispatch)
	{
		return false;
	}

	UMissionDefinition* Mission = FindSameProblem(Offer.definition, Offer.target.Zone);
	const bool bField = Mission == nullptr;
	if (bField)
	{
		UDispatchFieldMission* Field = NewObject<UDispatchFieldMission>(this);
		Field->Order.Id = FGuid::NewGuid();
		Field->Order.Source = Offer.definition.Get();
		Field->Order.Target = Offer.target;
		if (Offer.target.Resource.IsValid())
		{
			const float Most = static_cast<float>(FMath::Max(1, GetDefault<UDispatchMissionSettings>()->UnitsToBringBack));
			Field->Order.Wanted = FMath::Max(1.f, FMath::Min(Most, FMath::FloorToFloat(Offer.target.ResourceAvailable)));
		}
		Field->Build();
		Mission = Field;
	}
	if (!Missions->TakeMission(Mission))
	{
		return false;
	}
	if (bField)
	{
		// The player goes instead of a team. (A repair stays on the board: help can still be sent.)
		Dispatch->DeclineOffer(Offer.offerId);
	}
	OutMessage = FText::Format(GameText::Get(TEXT("DispatchMission.Taken"), LOCTEXT("Taken", "{0}: this one is yours.")), Mission->Title);
	return true;
}

void UDispatchMissionBridge::HandlePlayerDeposited(FGameplayTag Resource, float Amount)
{
	UDispatchFieldMission* Field = GetFieldMission();
	UMissionRunSubsystem* Missions = GetMissions();
	if (!Field || !Missions || Field->Order.Wanted <= 0.f || !Resource.MatchesTag(Field->Order.Target.Resource))
	{
		return;
	}
	Field->Order.Deposited += Amount;
	if (Field->Order.Deposited + KINDA_SMALL_NUMBER >= Field->Order.Wanted)
	{
		// Found somewhere else on the way: the crew eats all the same.
		Missions->CompleteObjective(DispatchMissionTags::Objective_Field_Reach);
		Missions->CompleteObjective(DispatchMissionTags::Objective_Field_Bring);
	}
}

void UDispatchMissionBridge::Refresh()
{
	UMissionRunSubsystem* Missions = GetMissions();
	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this);
	const UWorld* World = GetWorld();
	if (!Missions || !Dispatch || !World)
	{
		return;
	}

	// The running one too: a team already on its way may still get there first.
	TArray<UMissionDefinition*> Known = Missions->GetOfferedMissions();
	UMissionDefinition* Running = Missions->IsMissionRunning() ? Missions->GetActiveMission() : nullptr;
	if (Running && !Running->IsA<UDispatchFieldMission>())
	{
		Known.Add(Running);
	}
	for (UMissionDefinition* Mission : Known)
	{
		if (Mission->IsA<UDispatchFieldMission>())
		{
			// Put off: the Dispatch will offer the trip again when it makes sense.
			Missions->WithdrawOffer(Mission);
			continue;
		}
		TArray<FText> Names;
		for (const FGuid& TeamId : FindTeamsOn(Mission))
		{
			FDispatchActiveMission Team;
			Dispatch->TryGetActiveMission(TeamId, Team);
			for (const FName& Agent : Team.activeAgentIds)
			{
				Names.Add(Dispatch->GetAgentDisplayName(Agent));
			}
		}
		const FText Note = Names.Num() == 0 ? FText::GetEmpty()
			: Names.Num() == 1 ? FText::Format(GameText::Get(TEXT("DispatchMission.Note.One"), LOCTEXT("Note.One", "{0} is on it")), Names[0])
			: FText::Format(GameText::Get(TEXT("DispatchMission.Note.Team"), LOCTEXT("Note.Team", "Team of {0} on it")), FText::AsNumber(Names.Num()));
		Missions->SetMissionNote(Mission, DispatchMissionBridgePrivate::NoteSource, Note, {}, /*bHelpOnTheWay*/ Names.Num() > 0);
	}

	UDispatchFieldMission* Field = GetFieldMission();
	if (!Field || Missions->GetState() != EMissionRunState::Outbound || !Missions->IsObjectivePending(DispatchMissionTags::Objective_Field_Reach))
	{
		return;
	}
	const UGameInstance* GameInstance = World->GetGameInstance();
	const UZoneResourceSubsystem* Zones = GameInstance ? GameInstance->GetSubsystem<UZoneResourceSubsystem>() : nullptr;
	const APlayerController* Controller = World->GetFirstPlayerController();
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	if (Zones && Pawn && Zones->FindZoneAtLocation(Pawn->GetActorLocation()).MatchesTag(Field->Order.Target.Zone))
	{
		if (Field->Order.Wanted <= 0.f)
		{
			if (UDispatchZoneService* ZoneService = Dispatch->GetZoneService())
			{
				ZoneService->DiscoverZone(Field->Order.Target.Zone);
			}
		}
		Missions->CompleteObjective(DispatchMissionTags::Objective_Field_Reach);
	}
}

// ---------------------------------------------------------------------------------------------
// Save

bool UDispatchMissionBridge::GetSaveData(FDispatchFieldSaveData& OutData) const
{
	const UDispatchFieldMission* Field = GetFieldMission();
	const UMissionRunSubsystem* Missions = GetMissions();
	if (!Field || !Missions)
	{
		return false;
	}
	const FMissionRunSaveData Run = Missions->GetSaveData();
	OutData.Order = Field->Order;
	OutData.State = Run.State;
	OutData.bLeftStartArea = Run.bLeftStartArea;
	OutData.Progress = Run.Running;
	return true;
}

void UDispatchMissionBridge::RestoreSaveData(const FDispatchFieldSaveData& Data)
{
	UMissionRunSubsystem* Missions = GetMissions();
	if (!Missions || !Data.Order.Id.IsValid() || Data.State == EMissionRunState::None)
	{
		return;
	}
	if (UDispatchFieldMission* Alive = GetFieldMission())
	{
		// Same session: the missions' own record found the object again.
		if (Alive->Order.Id == Data.Order.Id)
		{
			Alive->Order = Data.Order;
			return;
		}
	}
	else if (Missions->IsMissionRunning())
	{
		return;
	}
	UDispatchFieldMission* Field = NewObject<UDispatchFieldMission>(this);
	Field->Order = Data.Order;
	Field->Build();

	FMissionRunSaveData Run = Missions->GetSaveData();
	Run.State = Data.State;
	Run.bLeftStartArea = Data.bLeftStartArea;
	Run.Running = Data.Progress;
	Run.Running.Mission = Field;
	Missions->RestoreSaveData(Run);
}

void UDispatchFieldSave::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);
	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("DispatchField"), this);
	}
}

UDispatchMissionBridge* UDispatchFieldSave::GetBridge() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UDispatchMissionBridge>() : nullptr;
}

FInstancedStruct UDispatchFieldSave::CaptureState_Implementation() const
{
	FDispatchFieldSaveData Data;
	if (const UDispatchMissionBridge* Bridge = GetBridge())
	{
		Bridge->GetSaveData(Data);
	}
	return FInstancedStruct::Make(Data);
}

void UDispatchFieldSave::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FDispatchFieldSaveData* Data = InState.GetPtr<FDispatchFieldSaveData>();
	UDispatchMissionBridge* Bridge = GetBridge();
	const UWorld* World = Bridge ? Bridge->GetWorld() : nullptr;
	if (!Data || !World || !Data->Order.Id.IsValid())
	{
		return;
	}
	// Next frame: the records come back in no fixed order, the missions' own must be there first.
	World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(Bridge, [Bridge, Saved = *Data]()
	{
		Bridge->RestoreSaveData(Saved);
	}));
}

#undef LOCTEXT_NAMESPACE
