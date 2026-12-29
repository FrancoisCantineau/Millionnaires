// UDispatchSubsystem: Radio log, services and save.
#include "Dispatch/Core/DispatchSubsystem.h"
#include "DispatchSubsystemPrivate.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Dispatch/Agents/DispatchAgentComponent.h"
#include "Dispatch/Agents/DispatchAgentProfile.h"
#include "Dispatch/Core/DispatchRadioLines.h"
#include "Dispatch/Core/DispatchServices.h"
#include "Dispatch/Core/DispatchSettings.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Dispatch/Map/DispatchMissionSiteActor.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "Dispatch/Missions/DispatchMissionEvent.h"
#include "DispatchModule.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "StructUtils/InstancedStruct.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "Dispatch"

// =============================================================================================
// Log and radio

FText UDispatchSubsystem::ShortTagName(const FGameplayTag& Tag)
{
	FString Name = Tag.ToString();
	int32 Dot = INDEX_NONE;
	if (Name.FindLastChar(TEXT('.'), Dot))
	{
		Name.RightChopInline(Dot + 1);
	}
	return FText::FromString(Name);
}

const UDispatchRadioLines* UDispatchSubsystem::GetRadioLines() const
{
	return RadioLines ? RadioLines.Get() : GetDefault<UDispatchRadioLines>();
}

FText UDispatchSubsystem::FormatLine(const FText& Pattern, FName AgentId, const FDispatchMissionTarget* Target, float Amount, const FText& ResourceOverride) const
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Agent"), GetAgentDisplayName(AgentId));
	Args.Add(TEXT("Zone"), Target ? (Target->ZoneName.IsEmpty() ? ShortTagName(Target->Zone) : Target->ZoneName) : FText::GetEmpty());
	Args.Add(TEXT("Resource"), !ResourceOverride.IsEmpty() ? ResourceOverride : (Target ? GetRadioLines()->GetResourceName(Target->Resource) : FText::GetEmpty()));
	FNumberFormattingOptions Format;
	Format.MaximumFractionalDigits = 1;
	Args.Add(TEXT("Amount"), FText::AsNumber(Amount, &Format));
	return FText::Format(Pattern, Args);
}

void UDispatchSubsystem::SayLine(const FGuid& MissionId, FName AgentId, const TArray<FDispatchRadioLine>& Lines, FRandomStream& Rng, FGameplayTag Kind, float Amount, FName SubjectAgentId, const FText& ResourceOverride)
{
	if (Lines.Num() == 0)
	{
		return;
	}
	const FDispatchRadioLine& Line = Lines[Rng.RandRange(0, Lines.Num() - 1)];
	const FDispatchActiveMission* M = FindMissionMutable(MissionId);
	const FDispatchMissionTarget Target = M ? M->target : FDispatchMissionTarget();

	const FName List = OnWordLine.IsBound() && !AgentId.IsNone() ? GetRadioLines()->FindListName(Lines) : NAME_None;
	if (!List.IsNone())
	{
		FDispatchLineRequest Request;
		Request.List = List;
		Request.AgentId = AgentId;
		Request.SubjectId = SubjectAgentId;
		Request.Zone = Target.Zone;
		Request.ZoneName = Target.ZoneName;
		Request.Resource = Target.Resource;
		Request.ResourceName = !ResourceOverride.IsEmpty() ? ResourceOverride : (Target.Resource.IsValid() ? GetRadioLines()->GetResourceName(Target.Resource) : FText::GetEmpty());
		Request.Amount = Amount;
		if (OnWordLine.Execute(Request))
		{
			// The log shows who talks in front of the line, like the lines of the lists.
			AddLog(MissionId, AgentId, FText::Format(GameText::Get(TEXT("Dispatch.Radio.SpokenLine"), LOCTEXT("SpokenLine", "{0}: {1}")), GetAgentDisplayName(AgentId), Request.Text), Kind, Request.Voice);
			return;
		}
	}

	const FText Text = FormatLine(Line.Text, SubjectAgentId.IsNone() ? AgentId : SubjectAgentId, M ? &Target : nullptr, Amount, ResourceOverride);
	AddLog(MissionId, AgentId, Text, Kind, Line.Voice);
}

void UDispatchSubsystem::AddLog(const FGuid& MissionId, FName AgentId, const FText& Text, FGameplayTag Kind, const TSoftObjectPtr<USoundBase>& Voice)
{
	if (Text.IsEmpty())
	{
		return;
	}
	FDispatchLogEntry Entry;
	Entry.Time = ElapsedSeconds;
	Entry.MissionId = MissionId;
	Entry.AgentId = AgentId;
	Entry.Text = Text;
	Entry.Kind = Kind.IsValid() ? Kind : DispatchTags::Log_System;
	Entry.Voice = Voice;

	RadioLog.Add(Entry);
	TrimLog();
	if (FDispatchActiveMission* M = FindMissionMutable(MissionId))
	{
		M->log.Add(Entry);
		if (M->log.Num() > DispatchPrivate::MaxMissionLog)
		{
			M->log.RemoveAt(0, M->log.Num() - DispatchPrivate::MaxMissionLog);
		}
	}
	UE_LOG(LogDispatch, Log, TEXT("[Dispatch][%s] %s: %s"), *Entry.Kind.ToString(), *GetAgentDisplayName(AgentId).ToString(), *Text.ToString());
	OnLogEntry.Broadcast(Entry);
}

void UDispatchSubsystem::TrimLog()
{
	const int32 Max = FMath::Max(10, GetDefault<UDispatchSettings>()->MaxLogEntries);
	if (RadioLog.Num() > Max)
	{
		RadioLog.RemoveAt(0, RadioLog.Num() - Max);
	}
}

void UDispatchSubsystem::PublishGameplayEvent(FGameplayTag EventTag, FName AgentId, FGameplayTag Zone, FGameplayTag Extra) const
{
	if (!EventTag.IsValid() || !GetDefault<UDispatchSettings>()->bPublishGameplayEvents)
	{
		return;
	}
	const UGameInstance* GI = GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}

	FEventContext Context;
	Context.EventTag = EventTag;
	Context.Name = AgentId;
	if (APawn* Pawn = GetAgentPawn(AgentId))
	{
		Context.Sender = Pawn;
		Context.Instigator = Pawn;
		Context.Location = Pawn->GetActorLocation();
	}
	if (const UWorld* World = GI->GetWorld())
	{
		Context.WorldTimeSeconds = World->GetTimeSeconds();
	}
	if (Zone.IsValid())
	{
		Context.AdditionalTags.AddTag(Zone);
	}
	if (Extra.IsValid())
	{
		Context.AdditionalTags.AddTag(Extra);
	}
	Bus->Broadcast(EventTag, Context);
}

// =============================================================================================
// Services

void UDispatchSubsystem::SetZoneService(UDispatchZoneService* Service)
{
	ZoneService = Service ? Service : NewObject<UDispatchZoneService>(this);
	ZoneService->Dispatch = this;
}

void UDispatchSubsystem::SetCrewService(UDispatchCrewService* Service)
{
	CrewService = Service ? Service : NewObject<UDispatchCrewService>(this);
	CrewService->Dispatch = this;
}

void UDispatchSubsystem::SetLoadoutService(UDispatchLoadoutService* Service)
{
	LoadoutService = Service ? Service : NewObject<UDispatchLoadoutService>(this);
	LoadoutService->Dispatch = this;
}

// =============================================================================================
// Save

FDispatchSaveData UDispatchSubsystem::ExportSaveData() const
{
	FDispatchSaveData Data;
	Data.ElapsedSeconds = ElapsedSeconds;
	Data.Day = Day;
	Data.Crew = Crew;
	Data.StockpileResources = StockpileResources;
	Data.StockpileItems = StockpileItems;
	Data.Reports = Reports;
	Data.OfferCounter = OfferCounter;
	Data.CompletedOnce = CompletedOnce;

	const int32 LogKeep = FMath::Min(RadioLog.Num(), 50);
	for (int32 i = RadioLog.Num() - LogKeep; i < RadioLog.Num(); ++i)
	{
		Data.Log.Add(RadioLog[i]);
	}

	for (const FDispatchMissionOffer& O : Offers)
	{
		FDispatchOfferSaveData& S = Data.Offers.AddDefaulted_GetRef();
		S.OfferId = O.offerId;
		S.Definition = O.definition.Get();
		S.Mode = O.missionMode;
		S.Location = O.missionLocation;
		S.Target = O.target;
		S.Difficulty = O.difficulty;
		S.WorldLocation = O.worldLocation;
		S.DayCreated = O.dayCreated;
		S.Seed = O.seed;
		S.TimeLimitSec = O.timeLimitSec;
		S.TimeRemainingSec = O.timeRemainingSec;
		S.bRequestedByPlayer = O.bRequestedByPlayer;
	}

	for (const FDispatchActiveMission& M : Missions)
	{
		if (M.IsFinished())
		{
			continue;
		}
		FDispatchMissionSaveData& S = Data.Missions.AddDefaulted_GetRef();
		S.MissionId = M.missionId;
		S.SourceOfferId = M.sourceOfferId;
		S.Definition = M.definition.Get();
		S.Mode = M.missionMode;
		S.Location = M.missionLocation;
		S.Target = M.target;
		S.Difficulty = M.difficulty;
		S.WorldLocation = M.worldLocation;
		S.SuccessChance01 = M.successChance01;
		S.SuccessModifier01 = M.successModifier01;
		S.AgentIds = M.agentIds;
		S.ActiveAgentIds = M.activeAgentIds;
		S.State = M.state;
		S.Outcome = M.outcome;
		S.StageTime = M.stageTime;
		S.StageDuration = M.stageDuration;
		S.Seed = M.seed;
		S.Haul = M.haul;
		S.Log = M.log;
		S.Casualties = M.casualties;
		S.FiredEventIds = M.firedEventIds;
		S.StartTime = M.startTime;
		S.bRecalled = M.bRecalled;
	}
	return Data;
}

void UDispatchSubsystem::ImportSaveData(const FDispatchSaveData& Data)
{
	Offers.Reset();
	Missions.Reset();
	PauseReasons.Reset();
	LowSupplyAlerted.Reset();

	ElapsedSeconds = Data.ElapsedSeconds;
	Day = FMath::Max(1, Data.Day);
	Crew = Data.Crew;
	StockpileResources = Data.StockpileResources;
	StockpileItems = Data.StockpileItems;
	Reports = Data.Reports;
	RadioLog = Data.Log;
	OfferCounter = Data.OfferCounter;
	CompletedOnce = Data.CompletedOnce;

	for (const FDispatchOfferSaveData& S : Data.Offers)
	{
		UDispatchMissionDefinition* Def = S.Definition.LoadSynchronous();
		if (!Def)
		{
			continue; // a mission the game no longer has
		}
		FDispatchMissionOffer& O = Offers.AddDefaulted_GetRef();
		O.offerId = S.OfferId;
		O.definition = Def;
		O.missionMode = S.Mode;
		O.missionLocation = S.Location;
		O.target = S.Target;
		O.difficulty = S.Difficulty;
		O.worldLocation = S.WorldLocation;
		O.dayCreated = S.DayCreated;
		O.seed = S.Seed;
		O.timeLimitSec = S.TimeLimitSec;
		O.timeRemainingSec = S.TimeRemainingSec;
		O.bRequestedByPlayer = S.bRequestedByPlayer;
	}

	for (const FDispatchMissionSaveData& S : Data.Missions)
	{
		UDispatchMissionDefinition* Def = S.Definition.LoadSynchronous();
		if (!Def)
		{
			UE_LOG(LogDispatch, Warning, TEXT("[Dispatch] Saved mission %s lost its definition: team sent home."), *S.MissionId.ToString());
			continue;
		}
		FDispatchActiveMission& M = Missions.AddDefaulted_GetRef();
		M.missionId = S.MissionId;
		M.sourceOfferId = S.SourceOfferId;
		M.definition = Def;
		M.missionMode = S.Mode;
		M.missionLocation = S.Location;
		M.target = S.Target;
		M.difficulty = S.Difficulty;
		M.worldLocation = S.WorldLocation;
		M.successChance01 = S.SuccessChance01;
		M.successModifier01 = S.SuccessModifier01;
		M.agentIds = S.AgentIds;
		M.activeAgentIds = S.ActiveAgentIds;
		M.state = S.State;
		M.outcome = S.Outcome;
		M.stageTime = S.StageTime;
		M.stageDuration = S.StageDuration;
		M.seed = S.Seed;
		M.haul = S.Haul;
		M.log = S.Log;
		M.casualties = S.Casualties;
		M.firedEventIds = S.FiredEventIds;
		M.startTime = S.StartTime;
		M.bRecalled = S.bRecalled;
		for (const FName& Id : M.agentIds)
		{
			if (const UDispatchAgentProfile* Profile = GetAgentProfile(Id))
			{
				M.assignedProfiles.AddUnique(const_cast<UDispatchAgentProfile*>(Profile));
			}
		}

		// Events of the current stage are rolled again; those already past are dropped.
		RollStageEvents(M, StageOf(M.state));
		const float Now = M.stageTime;
		M.pendingEvents.RemoveAll([Now](const FDispatchPendingEvent& P) { return P.TriggerAtStageTime < Now; });
	}

	// Agents marked out on a mission that no longer exists come home.
	for (FDispatchAgentState& Agent : Crew)
	{
		if (Agent.Status == EDispatchAgentStatus::OnMission && !FindMissionMutable(Agent.CurrentMissionId))
		{
			Agent.Status = EDispatchAgentStatus::Available;
			Agent.CurrentMissionId.Invalidate();
		}
	}

	// Crew members whose body stands in the level but who were added after the save.
	for (const TPair<FName, TWeakObjectPtr<APawn>>& Pair : AgentPawns)
	{
		if (!FindAgent(Pair.Key))
		{
			if (const APawn* Pawn = Pair.Value.Get())
			{
				if (const UDispatchAgentComponent* Agent = Pawn->FindComponentByClass<UDispatchAgentComponent>())
				{
					RegisterAgentProfile(Agent->GetProfile(), Agent->JoinsCrewOnBeginPlay());
				}
			}
		}
	}

	ScheduleNextOffer();
	OnRestored.Broadcast();
	OnPausedChanged.Broadcast(false);
}

FInstancedStruct UDispatchSubsystem::CaptureState_Implementation() const
{
	return FInstancedStruct::Make(ExportSaveData());
}

void UDispatchSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FDispatchSaveData* Data = InState.GetPtr<FDispatchSaveData>())
	{
		ImportSaveData(*Data);
	}
}

#undef LOCTEXT_NAMESPACE
