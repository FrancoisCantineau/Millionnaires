// UDispatchSubsystem: Lifecycle and time.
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
#include "Time/GameClockSubsystem.h"

#define LOCTEXT_NAMESPACE "Dispatch"

// =============================================================================================
// Lifecycle

void UDispatchSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Collection.InitializeDependency<UGameplayEventBus>();
	UGameClockSubsystem* Clock = Collection.InitializeDependency<UGameClockSubsystem>();
	Super::Initialize(Collection);

	ZoneService = NewObject<UDispatchZoneService>(this);
	ZoneService->Dispatch = this;
	LoadoutService = NewObject<UDispatchLoadoutService>(this);
	LoadoutService->Dispatch = this;

	PlayerService = NewObject<UDispatchPlayerService>(this);
	PlayerService->Dispatch = this;
	CrewService = NewObject<UDispatchCrewService>(this);
	CrewService->Dispatch = this;

	LoadSettingsContent();
	StartNewRun();

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("Dispatch"), this);
	}
	ListenToRecruitEvents();
	ListenToMoraleEvents();
	if (Clock)
	{
		Clock->OnTimeJumped.AddDynamic(this, &UDispatchSubsystem::HandleGameClockJumped);
	}
	bInitialized = true;
}

void UDispatchSubsystem::HandleGameClockJumped(double SecondsSkipped)
{
	if (bInitialized && GetDefault<UDispatchSettings>()->bFollowGameClockJumps)
	{
		AdvanceTime(static_cast<float>(SecondsSkipped));
	}
}

void UDispatchSubsystem::ListenToRecruitEvents()
{
	UGameInstance* GI = GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	for (const FName& TagName : GetDefault<UDispatchSettings>()->RecruitEventTags)
	{
		// Unknown tag = the plugin that sends it is disabled: nothing to listen to.
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(TagName, /*ErrorIfNotFound*/ false);
		if (!Tag.IsValid())
		{
			continue;
		}
		TWeakObjectPtr<UDispatchSubsystem> WeakThis(this);
		Bus->SubscribeNative(Tag, this, [WeakThis](const FEventContext& Context)
		{
			UDispatchSubsystem* Self = WeakThis.Get();
			UDispatchAgentProfile* Profile = Cast<UDispatchAgentProfile>(Context.Payload.Get());
			if (Self && Profile)
			{
				Self->RecruitAgent(Profile);
			}
		});
		UE_LOG(LogDispatch, Log, TEXT("[Dispatch] Hires crew on %s."), *Tag.ToString());
	}
}

void UDispatchSubsystem::Deinitialize()
{
	bInitialized = false;
	const UGameInstance* GameInstance = GetGameInstance();
	if (UGameClockSubsystem* Clock = GameInstance ? GameInstance->GetSubsystem<UGameClockSubsystem>() : nullptr)
	{
		Clock->OnTimeJumped.RemoveDynamic(this, &UDispatchSubsystem::HandleGameClockJumped);
	}
	AgentPawns.Reset();
	Super::Deinitialize();
}

UDispatchSubsystem* UDispatchSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UDispatchSubsystem>() : nullptr;
}

TStatId UDispatchSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UDispatchSubsystem, STATGROUP_Tickables);
}

ETickableTickType UDispatchSubsystem::GetTickableTickType() const
{
	return HasAnyFlags(RF_ClassDefaultObject) ? ETickableTickType::Never : ETickableTickType::Conditional;
}

bool UDispatchSubsystem::IsTickable() const
{
	return bInitialized && !IsPaused();
}

UWorld* UDispatchSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetWorld() : nullptr;
}

void UDispatchSubsystem::Tick(float DeltaTime)
{
	if (DeltaTime > 0.f)
	{
		Simulate(DeltaTime);
	}
}

void UDispatchSubsystem::LoadSettingsContent()
{
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();

	for (const TSoftObjectPtr<UDispatchMissionDefinition>& Soft : Settings->MissionDefinitions)
	{
		if (UDispatchMissionDefinition* Def = Soft.LoadSynchronous())
		{
			Definitions.AddUnique(Def);
		}
	}

	RadioLines = Settings->RadioLines.LoadSynchronous();
	if (!RadioLines)
	{
		RadioLines = NewObject<UDispatchRadioLines>(this, TEXT("DefaultRadioLines"));
	}
	else
	{
		// Never edit the asset itself: work on a copy so the defaults do not end up saved in it.
		RadioLines = DuplicateObject<UDispatchRadioLines>(RadioLines, this);
	}
	RadioLines->FillMissingWithDefaults();
}

void UDispatchSubsystem::ResetRuntime()
{
	Crew.Reset();
	Offers.Reset();
	Missions.Reset();
	Reports.Reset();
	RadioLog.Reset();
	StockpileResources.Reset();
	StockpileItems.Reset();
	CompletedOnce.Reset();
	PauseReasons.Reset();
	LowSupplyAlerted.Reset();
	ElapsedSeconds = 0.0;
	Day = 1;
	OfferCounter = 0;
	CrewTickAccumulator = 0.f;
}

void UDispatchSubsystem::StartNewRun()
{
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();

	ResetRuntime();
	bAutoSpawnOffers = Settings->bAutoSpawnOffers;
	OfferIntervalRangeSec = Settings->OfferIntervalRangeSec;
	RunSeed = FMath::Rand();

	for (const TSoftObjectPtr<UDispatchAgentProfile>& Soft : Settings->StartingCrew)
	{
		if (UDispatchAgentProfile* Profile = Soft.LoadSynchronous())
		{
			RegisterAgentProfile(Profile, Profile->bInCrewAtStart);
		}
	}

	// Bodies already in the level keep their crew member.
	for (const TPair<FName, TWeakObjectPtr<APawn>>& Pair : AgentPawns)
	{
		if (const APawn* Pawn = Pair.Value.Get())
		{
			if (const UDispatchAgentComponent* Agent = Pawn->FindComponentByClass<UDispatchAgentComponent>())
			{
				if (UDispatchAgentProfile* Profile = Agent->GetProfile())
				{
					RegisterAgentProfile(Profile, Agent->JoinsCrewOnBeginPlay());
				}
			}
		}
	}

	StockpileItems = Settings->StartingArmory;
	StockpileItems.RemoveAll([](const FDispatchStockpileItem& Line) { return Line.Item.IsNull() || Line.Count <= 0; });
	StockpileResources = Settings->StartingStockpile;
	if (StockpileResources.Num() == 0)
	{
		StockpileResources.Add(DispatchTags::Resource_Food, 8.f);
	}

	ScheduleNextOffer();
	UE_LOG(LogDispatch, Log, TEXT("[Dispatch] New run: %d crew, %d mission definitions."), Crew.Num(), Definitions.Num());
	OnRestored.Broadcast();
}

// =============================================================================================
// Time

void UDispatchSubsystem::Simulate(float DeltaSeconds)
{
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();

	ElapsedSeconds += DeltaSeconds;

	if (!bExternalDay)
	{
		const int32 NewDay = 1 + FMath::FloorToInt(ElapsedSeconds / FMath::Max(60.f, Settings->SecondsPerDay));
		if (NewDay > Day)
		{
			const int32 Passed = NewDay - Day;
			Day = NewDay;
			OnNewDay(Passed);
		}
	}

	TickOffers(DeltaSeconds);
	TickMissions(DeltaSeconds);

	CrewTickAccumulator += DeltaSeconds;
	if (CrewTickAccumulator >= DispatchPrivate::CrewTickStepSec)
	{
		TickCrew(CrewTickAccumulator);
		CrewTickAccumulator = 0.f;
	}
}

void UDispatchSubsystem::AdvanceTime(float Seconds)
{
	// Small steps so events and stage changes keep their order.
	float Remaining = FMath::Max(0.f, Seconds);
	while (Remaining > DispatchPrivate::Epsilon)
	{
		const float Step = FMath::Min(1.f, Remaining);
		Simulate(Step);
		Remaining -= Step;
	}
}

void UDispatchSubsystem::SetDayFromExternalClock(int32 NewDay)
{
	bExternalDay = true;
	if (NewDay > Day)
	{
		const int32 Passed = NewDay - Day;
		Day = NewDay;
		OnNewDay(Passed);
	}
	else
	{
		Day = FMath::Max(1, NewDay);
	}
}

void UDispatchSubsystem::SetPaused(FName Reason, bool bPaused)
{
	const bool bWasPaused = IsPaused();
	if (bPaused)
	{
		PauseReasons.Add(Reason);
	}
	else
	{
		PauseReasons.Remove(Reason);
	}
	if (bWasPaused != IsPaused())
	{
		OnPausedChanged.Broadcast(IsPaused());
	}
}

void UDispatchSubsystem::OnNewDay(int32 DaysPassed)
{
	for (int32 i = 0; i < DaysPassed; ++i)
	{
		ApplyUpkeep();
	}
	if (ZoneService)
	{
		ZoneService->OnDaysPassed(static_cast<float>(DaysPassed));
	}
	CheckLowSupplies();
	OnDayChanged.Broadcast(Day);
	UE_LOG(LogDispatch, Log, TEXT("[Dispatch] Day %d"), Day);
}

#undef LOCTEXT_NAMESPACE
