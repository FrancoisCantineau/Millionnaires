#include "EndingSubsystem.h"

#include "Core/GameplayEventContext.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "EndingsLog.h"
#include "EndingsSettings.h"
#include "EndingsTags.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "StructUtils/InstancedStruct.h"
#include "Time/GameClockSubsystem.h"
#include "TimerManager.h"

UEndingSubsystem* UEndingSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UEndingSubsystem>() : nullptr;
}

void UEndingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// They must exist before us (subsystem init order is not guaranteed).
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Collection.InitializeDependency<UGameClockSubsystem>();
	Super::Initialize(Collection);

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("Endings"), this);
	}
	const UEndingScriptAsset* Endings = GetScript();
	if (!Bus || !Endings)
	{
		return;
	}
	const FGameplayTag Learned = FGameplayTag::RequestGameplayTag(GetDefault<UEndingsSettings>()->KnowledgeEvent, /*ErrorIfNotFound*/ false);
	if (Learned.IsValid())
	{
		Subscriptions.Emplace(Learned, Bus->SubscribeNative(Learned, this, [this](const FEventContext& Context) { HandleKnowledge(Context); }));
	}
	for (const FEndingCounter& Counter : Endings->Counters)
	{
		const FGameplayTag EventTag = FGameplayTag::RequestGameplayTag(Counter.Event, /*ErrorIfNotFound*/ false);
		if (EventTag.IsValid())
		{
			const FName Fact = Counter.Fact;
			Subscriptions.Emplace(EventTag, Bus->SubscribeNative(EventTag, this, [this, Fact](const FEventContext& Context) { HandleCounter(Fact, Context); }));
		}
	}
}

void UEndingSubsystem::Deinitialize()
{
	StopWaiting();
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		GameInstance->GetTimerManager().ClearTimer(EpilogueTimer);
	}
	if (UGameplayEventBus* Bus = GetBus())
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Subscription : Subscriptions)
		{
			Bus->Unsubscribe(Subscription.Key, Subscription.Value);
		}
	}
	Subscriptions.Reset();
	Super::Deinitialize();
}

UGameplayEventBus* UEndingSubsystem::GetBus() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UGameplayEventBus>() : nullptr;
}

UEndingScriptAsset* UEndingSubsystem::GetScript() const
{
	if (!Script)
	{
		const TSoftObjectPtr<UEndingScriptAsset>& Asset = GetDefault<UEndingsSettings>()->Script;
		Script = Asset.IsNull() ? nullptr : Asset.LoadSynchronous();
	}
	return Script;
}

const FEndingStage* UEndingSubsystem::GetStage() const
{
	const UEndingScriptAsset* Endings = GetScript();
	return Endings ? Endings->FindStage(Data.Stage) : nullptr;
}

// --- What happens in the game ---------------------------------------------------------------------

void UEndingSubsystem::HandleKnowledge(const FEventContext& Context)
{
	Data.Known.AppendTags(Context.AdditionalTags);
	const UEndingScriptAsset* Endings = GetScript();
	if (Data.Stage.IsNone() && Endings && Endings->Stages.Num() > 0 && !Endings->StartsWith.IsEmpty() && Data.Known.HasAllExact(Endings->StartsWith))
	{
		EnterStage(Endings->Stages[0].Id);
	}
}

void UEndingSubsystem::HandleCounter(FName Fact, const FEventContext& Context)
{
	const UEndingScriptAsset* Endings = GetScript();
	const FEndingCounter* Counter = Endings ? Endings->Counters.FindByPredicate([Fact](const FEndingCounter& Each) { return Each.Fact == Fact; }) : nullptr;
	if (!Counter || !Context.AdditionalTags.HasAllExact(Counter->WithTags))
	{
		return;
	}
	if (Counter->bOncePerName && !Context.Name.IsNone())
	{
		const FString Key = Fact.ToString() + TEXT("/") + Context.Name.ToString();
		if (Data.Counted.Contains(Key))
		{
			return;
		}
		Data.Counted.Add(Key);
	}
	++Data.Facts.FindOrAdd(Fact);
}

// --- Stages -----------------------------------------------------------------------------------------

void UEndingSubsystem::EnterStage(FName StageId)
{
	const UEndingScriptAsset* Endings = GetScript();
	const FEndingStage* Stage = Endings ? Endings->FindStage(StageId) : nullptr;
	if (!Stage)
	{
		UE_LOG(LogEndings, Warning, TEXT("No stage %s."), *StageId.ToString());
		return;
	}
	StopWaiting();
	Data.Stage = StageId;
	UE_LOG(LogEndings, Log, TEXT("Stage %s"), *StageId.ToString());
	if (Stage->WaitHours > 0.f)
	{
		const UGameInstance* GameInstance = GetGameInstance();
		const UGameClockSubsystem* Clock = GameInstance ? GameInstance->GetSubsystem<UGameClockSubsystem>() : nullptr;
		WaitFor(Clock ? Clock->HoursToGameSeconds(Stage->WaitHours) : 0.0);
	}
	OnStageChanged.Broadcast();
	if (UGameplayEventBus* Bus = GetBus())
	{
		const FGameplayTag Learned = FGameplayTag::RequestGameplayTag(GetDefault<UEndingsSettings>()->KnowledgeEvent, /*ErrorIfNotFound*/ false);
		if (!Stage->Teaches.IsEmpty() && Learned.IsValid())
		{
			Bus->PublishEventWithDetails(Learned, nullptr, Stage->Teaches);
		}
		if (!Stage->Tags.IsEmpty())
		{
			Bus->PublishEventWithDetails(EndingsTags::Event_Ending_Stage, nullptr, Stage->Tags, 0.f, StageId);
		}
	}
}

void UEndingSubsystem::WaitFor(double GameSeconds)
{
	StopWaiting();
	const UGameInstance* GameInstance = GetGameInstance();
	if (UGameClockSubsystem* Clock = GameInstance ? GameInstance->GetSubsystem<UGameClockSubsystem>() : nullptr)
	{
		// The clock keeps the delay when a save moves its time.
		WaitHandle = Clock->ScheduleNativeIn(GameSeconds, this, [this]()
		{
			WaitHandle = 0;
			EndWait();
		});
	}
}

void UEndingSubsystem::StopWaiting()
{
	const UGameInstance* GameInstance = GetGameInstance();
	UGameClockSubsystem* Clock = GameInstance ? GameInstance->GetSubsystem<UGameClockSubsystem>() : nullptr;
	if (Clock && WaitHandle > 0)
	{
		Clock->CancelScheduled(WaitHandle);
	}
	WaitHandle = 0;
}

double UEndingSubsystem::GetWaitLeft() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UGameClockSubsystem* Clock = GameInstance ? GameInstance->GetSubsystem<UGameClockSubsystem>() : nullptr;
	const double At = Clock && WaitHandle > 0 ? Clock->GetScheduledTime(WaitHandle) : -1.0;
	return At < 0.0 ? -1.0 : FMath::Max(At - Clock->GetGameTimeSeconds(), 0.0);
}

void UEndingSubsystem::EndWait()
{
	const FEndingStage* Stage = GetStage();
	if (Stage && Stage->WaitHours > 0.f)
	{
		EnterStage(Stage->AfterWait);
	}
}

// --- Choices ----------------------------------------------------------------------------------------

TArray<FEndingOffer> UEndingSubsystem::GetOffers(FName Place) const
{
	TArray<FEndingOffer> Offers;
	const FEndingStage* Stage = GetStage();
	if (!Stage || !Data.Pending.IsNone())
	{
		return Offers; // too early, or the epilogue is coming
	}
	for (const FEndingChoice& Choice : Stage->Choices)
	{
		if (Choice.Places.Num() > 0 && !Choice.Places.Contains(Place))
		{
			continue;
		}
		bool bHidden = false;
		TArray<FText> Missing;
		for (const FEndingNeed& Need : Choice.Needs)
		{
			if (!Data.Known.HasTagExact(Need.Knows) && !Need.NotAskedAt.Contains(Place))
			{
				bHidden |= Need.Missing.IsEmpty();
				// Two pieces of knowledge can share one sentence.
				if (!Missing.ContainsByPredicate([&Need](const FText& Said) { return Said.EqualTo(Need.Missing); }))
				{
					Missing.Add(Need.Missing);
				}
			}
		}
		if (!bHidden)
		{
			FEndingOffer& Offer = Offers.AddDefaulted_GetRef();
			Offer.Choice = Choice;
			Offer.Missing = FText::Join(FText::FromString(TEXT("\n\n")), Missing);
		}
	}
	return Offers;
}

bool UEndingSubsystem::Choose(FName ChoiceId, FName Place, AActor* Who, FText& OutAnswer)
{
	const TArray<FEndingOffer> Offers = GetOffers(Place);
	const FEndingOffer* Offer = Offers.FindByPredicate([ChoiceId](const FEndingOffer& Each) { return Each.Choice.Id == ChoiceId; });
	if (!Offer)
	{
		OutAnswer = FText::GetEmpty();
		return false;
	}
	if (!Offer->IsOpen())
	{
		OutAnswer = Offer->Missing;
		return false;
	}
	const FEndingChoice& Choice = Offer->Choice;
	UE_LOG(LogEndings, Log, TEXT("Chosen: %s"), *ChoiceId.ToString());
	OutAnswer = Choice.Result;
	Data.Facts.Add(Choice.Id, 1);
	if (!Choice.Ending.IsNone())
	{
		Data.Pending = Choice.Ending;
		ArmEpilogue();
	}
	if (!Choice.GoesTo.IsNone())
	{
		EnterStage(Choice.GoesTo);
	}
	if (UGameplayEventBus* Bus = GetBus())
	{
		Bus->PublishEventWithDetails(EndingsTags::Event_Ending_Chosen, Who, Choice.Tags, 0.f, ChoiceId, Who);
	}
	return true;
}

// --- Epilogue ---------------------------------------------------------------------------------------

bool UEndingSubsystem::Describe(FName Epilogue, FEndingShow& Out) const
{
	const UEndingScriptAsset* Endings = GetScript();
	const FEndingEpilogue* Found = Endings ? Endings->FindEpilogue(Epilogue) : nullptr;
	if (!Found)
	{
		return false;
	}
	Out.Id = Found->Id;
	Out.Title = Found->Title;
	Out.GoingOn = Found->GoingOn;
	Out.Pages.Reset();
	for (const FEndingPage& Page : Found->Pages)
	{
		const bool bUntrue = Page.Conditions.ContainsByPredicate([this](const FEndingCondition& Condition)
		{
			const int32 Value = GetFact(Condition.Fact);
			return Value < Condition.Min || (Condition.Max >= 0 && Value > Condition.Max);
		});
		if (!bUntrue)
		{
			Out.Pages.Add(Page.Text);
		}
	}
	return true;
}

void UEndingSubsystem::ArmEpilogue()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		GameInstance->GetTimerManager().SetTimer(EpilogueTimer, FTimerDelegate::CreateUObject(this, &UEndingSubsystem::ShowPending),
			FMath::Max(GetDefault<UEndingsSettings>()->EpilogueDelay, 0.1f), false);
	}
}

APlayerController* UEndingSubsystem::GetPlayer() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
	return World ? World->GetFirstPlayerController() : nullptr;
}

void UEndingSubsystem::ShowPending()
{
	// Fallen or blacked out since the choice: someone else is about to stand up, the end waits for them.
	const APlayerController* Player = GetPlayer();
	if (Player && Player->IsMoveInputIgnored())
	{
		ArmEpilogue();
		return;
	}
	const FName Epilogue = Data.Pending;
	Data.Pending = NAME_None;
	Show(Epilogue);
}

bool UEndingSubsystem::Show(FName Epilogue)
{
	FEndingShow What;
	if (!Describe(Epilogue, What))
	{
		UE_LOG(LogEndings, Warning, TEXT("No epilogue %s."), *Epilogue.ToString());
		return false;
	}
	Data.Seen.AddUnique(Epilogue);
	if (UGameplayEventBus* Bus = GetBus())
	{
		// The player is its Instigator: terminals and workbenches only let go of the one an event is about.
		const APlayerController* Player = GetPlayer();
		Bus->PublishEventWithDetails(EndingsTags::Event_Ending_Begins, nullptr, FGameplayTagContainer(), 0.f, Epilogue, Player ? Player->GetPawn() : nullptr);
	}
	OnShow.Broadcast(What);
	return true;
}

bool UEndingSubsystem::StartNewGame()
{
	bool bHandled = false;
	OnNewGame.Broadcast(bHandled);
	return bHandled;
}

// --- Save -------------------------------------------------------------------------------------------

void UEndingSubsystem::Apply(const FEndingSaveData& NewData)
{
	StopWaiting();
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		GameInstance->GetTimerManager().ClearTimer(EpilogueTimer);
	}
	Data = NewData;
	if (Data.WaitLeft >= 0.0)
	{
		WaitFor(Data.WaitLeft);
	}
	if (!Data.Pending.IsNone())
	{
		ArmEpilogue();
	}
	OnStageChanged.Broadcast();
}

void UEndingSubsystem::ResetEndings()
{
	Apply(FEndingSaveData());
}

FInstancedStruct UEndingSubsystem::CaptureState_Implementation() const
{
	FEndingSaveData Saved = Data;
	Saved.WaitLeft = GetWaitLeft();
	return FInstancedStruct::Make(Saved);
}

void UEndingSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FEndingSaveData* Saved = InState.GetPtr<FEndingSaveData>())
	{
		Apply(*Saved);
	}
}

// --- Console ----------------------------------------------------------------------------------------

#if !UE_BUILD_SHIPPING

static FAutoConsoleCommandWithWorldAndArgs GEndingStatusCmd(
	TEXT("ending.status"),
	TEXT("ending.status: the stage, what was counted, what the player knows."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		const UEndingSubsystem* Endings = UEndingSubsystem::Get(World);
		const UEndingScriptAsset* Script = Endings ? Endings->GetScript() : nullptr;
		if (!Script)
		{
			UE_LOG(LogEndings, Display, TEXT("No endings: Project Settings > Game > Endings > Script."));
			return;
		}
		const FEndingStage* Stage = Endings->GetStage();
		UE_LOG(LogEndings, Display, TEXT("Stage %s, %.0f game seconds left"), Stage ? *Stage->Id.ToString() : TEXT("none"), Endings->GetWaitLeft());
		if (!Stage)
		{
			UE_LOG(LogEndings, Display, TEXT("  starts once these are known: %s"), *Script->StartsWith.ToStringSimple());
		}
		else
		{
			for (const FEndingChoice& Choice : Stage->Choices)
			{
				UE_LOG(LogEndings, Display, TEXT("  choice %s"), *Choice.Id.ToString());
			}
		}
		for (const FEndingCounter& Counter : Script->Counters)
		{
			UE_LOG(LogEndings, Display, TEXT("  %s = %d"), *Counter.Fact.ToString(), Endings->GetFact(Counter.Fact));
		}
		for (const FEndingEpilogue& Epilogue : Script->Epilogues)
		{
			UE_LOG(LogEndings, Display, TEXT("  %s epilogue %s"), Endings->HasSeen(Epilogue.Id) ? TEXT("[x]") : TEXT("[ ]"), *Epilogue.Id.ToString());
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GEndingLearnCmd(
	TEXT("ending.learn"),
	TEXT("ending.learn <tag|start>: the player knows this (start: all it takes to begin)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const UEndingSubsystem* Endings = UEndingSubsystem::Get(World);
		const UEndingScriptAsset* Script = Endings ? Endings->GetScript() : nullptr;
		UGameplayEventBus* Bus = UGameplayEventBus::Get(World);
		const FGameplayTag Learned = FGameplayTag::RequestGameplayTag(GetDefault<UEndingsSettings>()->KnowledgeEvent, false);
		if (!Script || !Bus || !Learned.IsValid() || Args.Num() == 0)
		{
			return;
		}
		FGameplayTagContainer Knowledge;
		if (Args[0] == TEXT("start"))
		{
			Knowledge = Script->StartsWith;
		}
		else if (const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(*Args[0]), false); Tag.IsValid())
		{
			Knowledge.AddTag(Tag);
		}
		Bus->PublishEventWithDetails(Learned, nullptr, Knowledge);
	}));

static FAutoConsoleCommandWithWorldAndArgs GEndingChooseCmd(
	TEXT("ending.choose"),
	TEXT("ending.choose <choice> [place]: as if chosen from there."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UEndingSubsystem* Endings = Args.Num() > 0 ? UEndingSubsystem::Get(World) : nullptr)
		{
			FText Answer;
			const bool bDone = Endings->Choose(FName(*Args[0]), Args.Num() > 1 ? FName(*Args[1]) : FName(), nullptr, Answer);
			UE_LOG(LogEndings, Display, TEXT("%s %s"), bDone ? TEXT("Done.") : TEXT("Not possible."), *Answer.ToString());
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GEndingArriveCmd(
	TEXT("ending.arrive"),
	TEXT("ending.arrive: what is on its way is here."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UEndingSubsystem* Endings = UEndingSubsystem::Get(World))
		{
			Endings->EndWait();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GEndingShowCmd(
	TEXT("ending.show"),
	TEXT("ending.show <epilogue>: shows it now, with the pages that are true in this game."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UEndingSubsystem* Endings = Args.Num() > 0 ? UEndingSubsystem::Get(World) : nullptr)
		{
			Endings->Show(FName(*Args[0]));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GEndingResetCmd(
	TEXT("ending.reset"),
	TEXT("ending.reset: nothing known, nothing chosen."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UEndingSubsystem* Endings = UEndingSubsystem::Get(World))
		{
			Endings->ResetEndings();
		}
	}));

#endif // !UE_BUILD_SHIPPING
