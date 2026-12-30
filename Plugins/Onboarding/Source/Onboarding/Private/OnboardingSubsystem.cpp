#include "OnboardingSubsystem.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Core/SaveFrameworkSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Input/PlayerDevice.h"
#include "InputAction.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Modules/ModuleManager.h"
#include "OnboardingAction.h"
#include "OnboardingAnchorComponent.h"
#include "OnboardingCondition.h"
#include "OnboardingLesson.h"
#include "OnboardingLog.h"
#include "OnboardingPlayerComponent.h"
#include "OnboardingScenario.h"
#include "OnboardingSettings.h"
#include "OnboardingTags.h"
#include "Sound/SoundBase.h"
#include "StructUtils/InstancedStruct.h"
#include "Text/GameTextSettings.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "Onboarding"

namespace OnboardingPrivate
{
	static const TCHAR* UserSettingsSection = TEXT("Onboarding");
	static const TCHAR* HintModeKey = TEXT("HintMode");

	static bool MatchesEvent(const FOnboardingTrigger& Trigger, const FEventContext& Context)
	{
		if (Trigger.Kind != EOnboardingTriggerKind::Event || !Trigger.EventTag.IsValid())
		{
			return false;
		}
		const bool bTagMatches = Trigger.bIncludeChildTags ? Context.EventTag.MatchesTag(Trigger.EventTag) : Context.EventTag == Trigger.EventTag;
		if (!bTagMatches)
		{
			return false;
		}
		if (!Trigger.RequiredTags.IsEmpty() && !Context.AdditionalTags.HasAll(Trigger.RequiredTags))
		{
			return false;
		}
		return Trigger.RequiredName.IsNone() || Trigger.RequiredName == Context.Name;
	}

	static bool MatchesInput(const FOnboardingTrigger& Trigger, FGameplayTag InputTag)
	{
		return Trigger.Kind == EOnboardingTriggerKind::Input && Trigger.InputTag.IsValid() && InputTag.MatchesTag(Trigger.InputTag);
	}

	static bool AnyEvent(const TArray<FOnboardingTrigger>& Triggers, const FEventContext& Context)
	{
		return Triggers.ContainsByPredicate([&Context](const FOnboardingTrigger& T) { return MatchesEvent(T, Context); });
	}

	static bool AnyInput(const TArray<FOnboardingTrigger>& Triggers, FGameplayTag InputTag)
	{
		return Triggers.ContainsByPredicate([InputTag](const FOnboardingTrigger& T) { return MatchesInput(T, InputTag); });
	}

	static FName WatchKey(const FName Owner, int32 Role, int32 Index)
	{
		return FName(*FString::Printf(TEXT("%s/%d/%d"), *Owner.ToString(), Role, Index));
	}
}

// --- Lifetime ---------------------------------------------------------------------------------

UOnboardingSubsystem* UOnboardingSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UOnboardingSubsystem>() : nullptr;
}

void UOnboardingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("Onboarding"), this);
	}
	if (Bus)
	{
		Bus->OnEventReceived.AddDynamic(this, &UOnboardingSubsystem::HandleBusEvent);
	}

	const UOnboardingSettings* Settings = GetDefault<UOnboardingSettings>();
	for (const FName& Name : Settings->QuietEvents)
	{
		QuietEventNames.Add(Name);
	}
	LoadHintMode();
	LoadAssets();
	bInitialized = true;
}

void UOnboardingSubsystem::Deinitialize()
{
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		Bus->OnEventReceived.RemoveDynamic(this, &UOnboardingSubsystem::HandleBusEvent);
	}
	bInitialized = false;
	OpenLessons.Reset();
	Routers.Reset();
	TextTokens.Reset();
	KeyNamer = nullptr;
	WaitingLessons.Reset();
	Anchors.Reset();
	HighlightOwners.Reset();
	Super::Deinitialize();
}

void UOnboardingSubsystem::LoadAssets()
{
	Lessons.Reset();
	Scenarios.Reset();
	IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();

	TArray<FAssetData> Assets;
	AssetRegistry.GetAssetsByClass(UOnboardingLesson::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
	for (const FAssetData& Asset : Assets)
	{
		UOnboardingLesson* Lesson = Cast<UOnboardingLesson>(Asset.GetAsset());
		if (!Lesson)
		{
			continue;
		}
		if (!Lesson->LessonTag.IsValid())
		{
			UE_LOG(LogOnboarding, Warning, TEXT("%s has no Lesson Tag: ignored."), *Lesson->GetName());
			continue;
		}
		if (Lessons.Contains(Lesson->LessonTag))
		{
			UE_LOG(LogOnboarding, Warning, TEXT("%s: lesson %s already defined by %s: ignored."), *Lesson->GetName(), *Lesson->LessonTag.ToString(), *Lessons[Lesson->LessonTag]->GetName());
			continue;
		}
		Lessons.Add(Lesson->LessonTag, Lesson);
		if (!Lesson->IsTeachable())
		{
			UE_LOG(LogOnboarding, Log, TEXT("Lesson %s cannot be taught in this build (no usable proof): skipped."), *Lesson->LessonTag.ToString());
		}
	}

	Assets.Reset();
	AssetRegistry.GetAssetsByClass(UOnboardingScenario::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
	for (const FAssetData& Asset : Assets)
	{
		if (UOnboardingScenario* Found = Cast<UOnboardingScenario>(Asset.GetAsset()))
		{
			Scenarios.Add(Found);
		}
	}
	GatherWatchedEvents();
	UE_LOG(LogOnboarding, Log, TEXT("%d lesson(s), %d scenario(s)."), Lessons.Num(), Scenarios.Num());
}

void UOnboardingSubsystem::GatherWatchedEvents()
{
	FGameplayTagContainer Events;
	auto FromTriggers = [&Events](const TArray<FOnboardingTrigger>& Triggers)
	{
		for (const FOnboardingTrigger& Trigger : Triggers)
		{
			if (Trigger.Kind == EOnboardingTriggerKind::Condition && Trigger.Condition)
			{
				Trigger.Condition->GetWatchedEvents(Events);
			}
		}
	};
	for (const TPair<FGameplayTag, TObjectPtr<UOnboardingLesson>>& Pair : Lessons)
	{
		FromTriggers(Pair.Value->Opportunities);
		FromTriggers(Pair.Value->CloseWhen);
		FromTriggers(Pair.Value->Struggles);
		FromTriggers(Pair.Value->Proofs);
		for (const UOnboardingCondition* Condition : Pair.Value->HoldWhile)
		{
			if (Condition)
			{
				Condition->GetWatchedEvents(Events);
			}
		}
	}
	for (const UOnboardingScenario* Found : Scenarios)
	{
		for (const FOnboardingBeat& Beat : Found->Beats)
		{
			FromTriggers(Beat.CompleteWhen);
		}
	}
	WatchedEvents.Reset();
	for (const FGameplayTag& EventTag : Events)
	{
		WatchedEvents.Add(EventTag);
	}
}

void UOnboardingSubsystem::NoteEvent(FGameplayTag EventTag)
{
	if (!WatchedEvents.Contains(EventTag))
	{
		return;
	}
	// Two events of the same frame keep their order.
	double Latest = -1.0;
	for (const TPair<FGameplayTag, double>& Pair : Data.EventTimes)
	{
		Latest = FMath::Max(Latest, Pair.Value);
	}
	Data.EventTimes.Add(EventTag, FMath::Max(Now(), Latest + 0.0001));
}

double UOnboardingSubsystem::GetLastEventTime(FGameplayTag EventTag) const
{
	const double* Found = Data.EventTimes.Find(EventTag);
	return Found ? *Found : -1.0;
}

// --- Tick -------------------------------------------------------------------------------------

TStatId UOnboardingSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UOnboardingSubsystem, STATGROUP_Tickables);
}

ETickableTickType UOnboardingSubsystem::GetTickableTickType() const
{
	return HasAnyFlags(RF_ClassDefaultObject) ? ETickableTickType::Never : ETickableTickType::Conditional;
}

bool UOnboardingSubsystem::IsTickable() const
{
	// Only while a player is there: the hint clocks count seconds of play.
	return bInitialized && PlayerComponent.IsValid();
}

UWorld* UOnboardingSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetWorld() : nullptr;
}

void UOnboardingSubsystem::Tick(float DeltaTime)
{
	Data.PlaySeconds += DeltaTime;
	if (bProcessing)
	{
		return;
	}
	TGuardValue<bool> Guard(bProcessing, true);

	if (FirstPlayCheckAt >= 0.0 && Now() >= FirstPlayCheckAt)
	{
		FirstPlayCheckAt = -1.0;
		CheckFirstPlay();
	}
	if (Now() >= NextPollAt)
	{
		NextPollAt = Now() + GetDefault<UOnboardingSettings>()->ConditionPollSeconds;
		PollConditions();
	}
	TickLessons();
	TickScenario();
	FlushPending();
}

// --- Player, inputs, events -------------------------------------------------------------------

void UOnboardingSubsystem::RegisterPlayer(UOnboardingPlayerComponent* Component)
{
	if (!Component)
	{
		return;
	}
	PlayerComponent = Component;
	ConditionWatches.Reset();

	if (Data.ScenarioStatus == EOnboardingScenarioStatus::Running && Scenario && !bBeatActive && NextBeatAt < 0.0)
	{
		// A new level, a loaded game, another crew member: the current beat goes on.
		StartOrResumeBeat();
	}
	else if (Data.ScenarioStatus != EOnboardingScenarioStatus::Running)
	{
		// Leaves a second for a save to be restored before a new game's scenario starts.
		FirstPlayCheckAt = Now() + 1.0;
	}
}

void UOnboardingSubsystem::UnregisterPlayer(UOnboardingPlayerComponent* Component)
{
	if (PlayerComponent.Get() == Component)
	{
		PlayerComponent.Reset();
		// Hints of the old pawn's world are meaningless in the next one.
		TArray<FGameplayTag> Open;
		OpenLessons.GetKeys(Open);
		for (const FGameplayTag& Tag : Open)
		{
			if (UOnboardingLesson* Lesson = FindLessonMutable(Tag))
			{
				Close(Lesson, /*bPublish*/ false);
			}
			else
			{
				EndOpenLesson(Tag);
			}
		}
		bBeatActive = false;
		NextBeatAt = -1.0;
	}
}

APawn* UOnboardingSubsystem::GetPlayerPawn() const
{
	const UOnboardingPlayerComponent* Component = PlayerComponent.Get();
	return Component ? Cast<APawn>(Component->GetOwner()) : nullptr;
}

void UOnboardingSubsystem::NotifyInput(FGameplayTag InputTag)
{
	if (!InputTag.IsValid() || !bInitialized)
	{
		return;
	}
	PendingInputs.Add(InputTag);
	if (!bProcessing)
	{
		TGuardValue<bool> Guard(bProcessing, true);
		FlushPending();
	}
}

void UOnboardingSubsystem::HandleBusEvent(const FEventContext& Context)
{
	if (!bInitialized)
	{
		return;
	}
	// A load announces again what was running and drops what runs now (Event.Mission.Aborted): not news.
	// What happened before the save is in the save.
	if (const USaveFrameworkSubsystem* Saves = GetGameInstance()->GetSubsystem<USaveFrameworkSubsystem>(); Saves && Saves->IsLoading())
	{
		return;
	}
	// Our own actions publish events too: they are handled once the current work is done.
	PendingEvents.Add(Context);
	if (!bProcessing)
	{
		TGuardValue<bool> Guard(bProcessing, true);
		FlushPending();
	}
}

void UOnboardingSubsystem::FlushPending()
{
	int32 Count = 0;
	while ((PendingEvents.Num() > 0 || PendingInputs.Num() > 0) && ++Count < 1000)
	{
		if (PendingEvents.Num() > 0)
		{
			const FEventContext Next = PendingEvents[0];
			PendingEvents.RemoveAt(0);
			ProcessEvent(Next);
		}
		else
		{
			const FGameplayTag Next = PendingInputs[0];
			PendingInputs.RemoveAt(0);
			ProcessInput(Next);
		}
	}
	if (Count >= 1000)
	{
		UE_LOG(LogOnboarding, Warning, TEXT("Event loop: an action publishes what triggers it. %d event(s) dropped."), PendingEvents.Num() + PendingInputs.Num());
		PendingEvents.Reset();
		PendingInputs.Reset();
	}
}

void UOnboardingSubsystem::ProcessEvent(const FEventContext& Context)
{
	if (HandleRequest(Context))
	{
		return;
	}
	if (QuietEventNames.Contains(Context.EventTag.GetTagName()))
	{
		QuietUntil = FMath::Max(QuietUntil, Now() + GetDefault<UOnboardingSettings>()->QuietSeconds);
	}

	NoteEvent(Context.EventTag);

	TArray<TObjectPtr<UOnboardingLesson>> All;
	Lessons.GenerateValueArray(All);
	for (UOnboardingLesson* Lesson : All)
	{
		if (!Lesson)
		{
			continue;
		}
		if (OnboardingPrivate::AnyEvent(Lesson->Proofs, Context)) { OnTriggerFired(Lesson, ETriggerRole::Proof); }
	}
	// Second pass, once every proof is counted: a lesson whose prerequisite was just learned by
	// this very event can open now.
	for (UOnboardingLesson* Lesson : All)
	{
		if (!Lesson)
		{
			continue;
		}
		if (OnboardingPrivate::AnyEvent(Lesson->CloseWhen, Context)) { OnTriggerFired(Lesson, ETriggerRole::Close); }
		if (OnboardingPrivate::AnyEvent(Lesson->Struggles, Context)) { OnTriggerFired(Lesson, ETriggerRole::Struggle); }
		if (OnboardingPrivate::AnyEvent(Lesson->Opportunities, Context)) { OnTriggerFired(Lesson, ETriggerRole::Opportunity); }
	}

	if (const FOnboardingBeat* Beat = bBeatActive ? GetCurrentBeat() : nullptr)
	{
		if (Beat->CompleteWhen.ContainsByPredicate([&Context](const FOnboardingTrigger& T) { return OnboardingPrivate::MatchesEvent(T, Context); }))
		{
			OnTriggerFired(nullptr, ETriggerRole::Beat);
		}
	}
}

void UOnboardingSubsystem::ProcessInput(FGameplayTag InputTag)
{
	TArray<TObjectPtr<UOnboardingLesson>> All;
	Lessons.GenerateValueArray(All);
	for (UOnboardingLesson* Lesson : All)
	{
		if (!Lesson)
		{
			continue;
		}
		if (OnboardingPrivate::AnyInput(Lesson->Proofs, InputTag)) { OnTriggerFired(Lesson, ETriggerRole::Proof); }
	}
	for (UOnboardingLesson* Lesson : All)
	{
		if (!Lesson)
		{
			continue;
		}
		if (OnboardingPrivate::AnyInput(Lesson->CloseWhen, InputTag)) { OnTriggerFired(Lesson, ETriggerRole::Close); }
		if (OnboardingPrivate::AnyInput(Lesson->Struggles, InputTag)) { OnTriggerFired(Lesson, ETriggerRole::Struggle); }
		if (OnboardingPrivate::AnyInput(Lesson->Opportunities, InputTag)) { OnTriggerFired(Lesson, ETriggerRole::Opportunity); }
	}
	if (const FOnboardingBeat* Beat = bBeatActive ? GetCurrentBeat() : nullptr)
	{
		if (Beat->CompleteWhen.ContainsByPredicate([InputTag](const FOnboardingTrigger& T) { return OnboardingPrivate::MatchesInput(T, InputTag); }))
		{
			OnTriggerFired(nullptr, ETriggerRole::Beat);
		}
	}
}

bool UOnboardingSubsystem::HandleRequest(const FEventContext& Context)
{
	if (Context.EventTag == OnboardingTags::Request_Onboarding_Open)
	{
		for (const FGameplayTag& Tag : Context.AdditionalTags)
		{
			OpenLesson(Tag);
		}
	}
	else if (Context.EventTag == OnboardingTags::Request_Onboarding_Learn)
	{
		for (const FGameplayTag& Tag : Context.AdditionalTags)
		{
			LearnLesson(Tag);
		}
	}
	else if (Context.EventTag == OnboardingTags::Request_Onboarding_StartScenario)
	{
		StartScenarioById(Context.Name);
	}
	else if (Context.EventTag == OnboardingTags::Request_Onboarding_SkipScenario)
	{
		SkipScenario();
	}
	else
	{
		return false;
	}
	return true;
}

void UOnboardingSubsystem::OnTriggerFired(UOnboardingLesson* Lesson, ETriggerRole Role)
{
	if (Role == ETriggerRole::Beat)
	{
		Data.bBeatTriggerFired = true;
		return;
	}
	if (!Lesson)
	{
		return;
	}
	const EOnboardingLessonStatus Status = GetLessonStatus(Lesson->LessonTag);
	switch (Role)
	{
	case ETriggerRole::Proof:
		AddProof(Lesson);
		break;
	case ETriggerRole::Close:
		WaitingLessons.Remove(Lesson->LessonTag);
		if (Status == EOnboardingLessonStatus::Open)
		{
			Close(Lesson, /*bPublish*/ true);
		}
		break;
	case ETriggerRole::Struggle:
		if (Status == EOnboardingLessonStatus::Open)
		{
			Struggle(Lesson);
		}
		break;
	case ETriggerRole::Opportunity:
		OnOpportunity(Lesson, /*bFromCondition*/ false);
		break;
	default:
		break;
	}
}

bool UOnboardingSubsystem::OnOpportunity(UOnboardingLesson* Lesson, bool bFromCondition)
{
	const EOnboardingLessonStatus Status = GetLessonStatus(Lesson->LessonTag);
	if (Status == EOnboardingLessonStatus::Learned)
	{
		TryReminder(Lesson);
		return true;
	}
	if (Status != EOnboardingLessonStatus::Dormant || !Lesson->bOpensOnOpportunity || TryOpen(Lesson, /*bForced*/ false) != EOpenResult::NotYet)
	{
		return true;
	}
	if (!bFromCondition && Lesson->OpportunityLastsSeconds > 0.f && IsHeld(Lesson))
	{
		WaitingLessons.Add(Lesson->LessonTag, Now() + Lesson->OpportunityLastsSeconds);
	}
	return false;
}

bool UOnboardingSubsystem::IsHeld(const UOnboardingLesson* Lesson) const
{
	const FOnboardingContext Context = MakeContext(Lesson->LessonTag);
	return Lesson->HoldWhile.ContainsByPredicate([&Context](const TObjectPtr<UOnboardingCondition>& Condition)
	{
		return Condition && Condition->IsAvailable() && Condition->IsMet(Context);
	});
}

void UOnboardingSubsystem::UpdateHeldLessons()
{
	bool bHintChanged = false;
	for (TPair<FGameplayTag, FOpenLesson>& Pair : OpenLessons)
	{
		const UOnboardingLesson* Lesson = FindLesson(Pair.Key);
		const bool bHeld = Lesson && IsHeld(Lesson);
		if (bHeld != Pair.Value.bHeld)
		{
			Pair.Value.bHeld = bHeld;
			bHintChanged |= Pair.Value.bHasScreenHint;
		}
	}
	if (bHintChanged)
	{
		RefreshScreenHint();
	}

	TArray<FGameplayTag> Waiting;
	WaitingLessons.GetKeys(Waiting);
	for (const FGameplayTag& Tag : Waiting)
	{
		UOnboardingLesson* Lesson = FindLessonMutable(Tag);
		if (!Lesson || Now() >= WaitingLessons[Tag] || TryOpen(Lesson, /*bForced*/ false) != EOpenResult::NotYet)
		{
			WaitingLessons.Remove(Tag);
		}
	}
}

void UOnboardingSubsystem::PollConditions()
{
	const FOnboardingContext BaseContext = MakeContext();
	if (!BaseContext.Player)
	{
		return;
	}
	UpdateHeldLessons();

	// Rising edge: a condition fires once when it has held SustainSeconds, then again only after it stopped holding.
	auto Check = [this, &BaseContext](const TArray<FOnboardingTrigger>& Triggers, FName Owner, int32 Role, FGameplayTag LessonTag) -> bool
	{
		bool bFired = false;
		for (int32 Index = 0; Index < Triggers.Num(); ++Index)
		{
			const FOnboardingTrigger& Trigger = Triggers[Index];
			if (Trigger.Kind != EOnboardingTriggerKind::Condition || !Trigger.Condition || !Trigger.Condition->IsAvailable())
			{
				continue;
			}
			FOnboardingContext Context = BaseContext;
			Context.LessonTag = LessonTag;
			FConditionWatch& Watch = ConditionWatches.FindOrAdd(OnboardingPrivate::WatchKey(Owner, Role, Index));
			if (Trigger.Condition->IsMet(Context))
			{
				if (Watch.TrueSince < 0.0)
				{
					Watch.TrueSince = Now();
				}
				if (!Watch.bFired && Now() - Watch.TrueSince >= Trigger.SustainSeconds)
				{
					Watch.bFired = true;
					bFired = true;
				}
			}
			else
			{
				Watch.TrueSince = -1.0;
				Watch.bFired = false;
			}
		}
		return bFired;
	};

	TArray<TObjectPtr<UOnboardingLesson>> All;
	Lessons.GenerateValueArray(All);
	for (UOnboardingLesson* Lesson : All)
	{
		if (!Lesson)
		{
			continue;
		}
		const FName Owner = Lesson->LessonTag.GetTagName();
		const EOnboardingLessonStatus Status = GetLessonStatus(Lesson->LessonTag);
		if (Status != EOnboardingLessonStatus::Learned || Lesson->ReminderAfterSeconds > 0.f)
		{
			if (Check(Lesson->Proofs, Owner, (int32)ETriggerRole::Proof, Lesson->LessonTag)) { OnTriggerFired(Lesson, ETriggerRole::Proof); }
		}
		if (GetLessonStatus(Lesson->LessonTag) == EOnboardingLessonStatus::Open)
		{
			if (Check(Lesson->CloseWhen, Owner, (int32)ETriggerRole::Close, Lesson->LessonTag)) { OnTriggerFired(Lesson, ETriggerRole::Close); }
			if (Check(Lesson->Struggles, Owner, (int32)ETriggerRole::Struggle, Lesson->LessonTag)) { OnTriggerFired(Lesson, ETriggerRole::Struggle); }
		}
		const EOnboardingLessonStatus Now2 = GetLessonStatus(Lesson->LessonTag);
		if ((Now2 == EOnboardingLessonStatus::Dormant && Lesson->bOpensOnOpportunity) || (Now2 == EOnboardingLessonStatus::Learned && Lesson->ReminderAfterSeconds > 0.f))
		{
			if (Check(Lesson->Opportunities, Owner, (int32)ETriggerRole::Opportunity, Lesson->LessonTag) && !OnOpportunity(Lesson, /*bFromCondition*/ true))
			{
				// Too early: as long as the condition stays met, the next poll asks again.
				for (int32 Index = 0; Index < Lesson->Opportunities.Num(); ++Index)
				{
					if (FConditionWatch* Watch = ConditionWatches.Find(OnboardingPrivate::WatchKey(Owner, (int32)ETriggerRole::Opportunity, Index)))
					{
						Watch->bFired = false;
					}
				}
			}
		}
	}

	if (const FOnboardingBeat* Beat = bBeatActive ? GetCurrentBeat() : nullptr)
	{
		if (Check(Beat->CompleteWhen, Beat->BeatId.IsNone() ? FName(TEXT("Beat")) : Beat->BeatId, (int32)ETriggerRole::Beat, FGameplayTag()))
		{
			OnTriggerFired(nullptr, ETriggerRole::Beat);
		}
	}
}

// --- Lessons ----------------------------------------------------------------------------------

UOnboardingLesson* UOnboardingSubsystem::FindLessonMutable(FGameplayTag LessonTag) const
{
	const TObjectPtr<UOnboardingLesson>* Found = Lessons.Find(LessonTag);
	return Found ? Found->Get() : nullptr;
}

const UOnboardingLesson* UOnboardingSubsystem::FindLesson(FGameplayTag LessonTag) const
{
	return FindLessonMutable(LessonTag);
}

TArray<UOnboardingLesson*> UOnboardingSubsystem::GetLessons() const
{
	TArray<UOnboardingLesson*> Result;
	for (const TPair<FGameplayTag, TObjectPtr<UOnboardingLesson>>& Pair : Lessons)
	{
		Result.Add(Pair.Value);
	}
	return Result;
}

bool UOnboardingSubsystem::IsLessonMet(FGameplayTag LessonTag) const
{
	const FOnboardingLessonRecord* Record = FindRecord(LessonTag);
	return Record && (Record->Status != EOnboardingLessonStatus::Dormant || Record->TimesOpened > 0 || Record->Proofs > 0);
}

TArray<UOnboardingLesson*> UOnboardingSubsystem::GetGuideLessons() const
{
	TArray<UOnboardingLesson*> Result;
	for (const TPair<FGameplayTag, TObjectPtr<UOnboardingLesson>>& Pair : Lessons)
	{
		if (Pair.Value && !Pair.Value->Summary.IsEmpty() && IsLessonMet(Pair.Key))
		{
			Result.Add(Pair.Value);
		}
	}
	Result.Sort([](const UOnboardingLesson& A, const UOnboardingLesson& B)
	{
		return A.GuideOrder != B.GuideOrder ? A.GuideOrder < B.GuideOrder : A.LessonTag.ToString() < B.LessonTag.ToString();
	});
	return Result;
}

FText UOnboardingSubsystem::GetGuideText(const UOnboardingLesson* Lesson) const
{
	return Lesson ? FormatHintText(Lesson->Summary, Lesson->SummaryAction.LoadSynchronous()) : FText::GetEmpty();
}

void UOnboardingSubsystem::RepeatLessons()
{
	TArray<FGameplayTag> Open;
	OpenLessons.GetKeys(Open);
	for (const FGameplayTag& Tag : Open)
	{
		EndOpenLesson(Tag);
	}
	WaitingLessons.Reset();
	ConditionWatches.Reset();
	Data.Lessons.Reset();
	UE_LOG(LogOnboarding, Log, TEXT("Every lesson will be taught again at its moment."));
	if (bBeatActive)
	{
		OpenBeatLessons();
	}
}

FOnboardingLessonRecord& UOnboardingSubsystem::GetRecord(FGameplayTag LessonTag)
{
	return Data.Lessons.FindOrAdd(LessonTag);
}

const FOnboardingLessonRecord* UOnboardingSubsystem::FindRecord(FGameplayTag LessonTag) const
{
	return Data.Lessons.Find(LessonTag);
}

EOnboardingLessonStatus UOnboardingSubsystem::GetLessonStatus(FGameplayTag LessonTag) const
{
	const FOnboardingLessonRecord* Record = FindRecord(LessonTag);
	return Record ? Record->Status : EOnboardingLessonStatus::Dormant;
}

bool UOnboardingSubsystem::IsLessonLearned(FGameplayTag LessonTag) const
{
	return GetLessonStatus(LessonTag) == EOnboardingLessonStatus::Learned;
}

bool UOnboardingSubsystem::IsLessonDone(FGameplayTag LessonTag) const
{
	const UOnboardingLesson* Lesson = FindLesson(LessonTag);
	return !Lesson || !Lesson->IsTeachable() || IsLessonLearned(LessonTag);
}

void UOnboardingSubsystem::OpenLesson(FGameplayTag LessonTag)
{
	if (UOnboardingLesson* Lesson = FindLessonMutable(LessonTag))
	{
		TryOpen(Lesson, /*bForced*/ true);
	}
	else
	{
		UE_LOG(LogOnboarding, Warning, TEXT("OpenLesson: no lesson %s."), *LessonTag.ToString());
	}
}

void UOnboardingSubsystem::LearnLesson(FGameplayTag LessonTag)
{
	if (UOnboardingLesson* Lesson = FindLessonMutable(LessonTag))
	{
		Learn(Lesson, /*bForced*/ true);
	}
	else if (LessonTag.IsValid())
	{
		GetRecord(LessonTag).Status = EOnboardingLessonStatus::Learned;
	}
}

UOnboardingSubsystem::EOpenResult UOnboardingSubsystem::TryOpen(UOnboardingLesson* Lesson, bool bForced)
{
	if (!Lesson || !GetDefault<UOnboardingSettings>()->bEnabled || !PlayerComponent.IsValid())
	{
		return EOpenResult::Refused;
	}
	const FGameplayTag Tag = Lesson->LessonTag;
	if (GetLessonStatus(Tag) != EOnboardingLessonStatus::Dormant || !Lesson->IsTeachable())
	{
		return EOpenResult::Refused;
	}
	// Prerequisites hold even for a forced open (a beat may list a lesson that follows another one:
	// it opens at its own moment, once the first one is learned).
	for (const FGameplayTag& Prerequisite : Lesson->Prerequisites)
	{
		if (!IsLessonDone(Prerequisite))
		{
			return EOpenResult::NotYet;
		}
	}
	// What a beat or a script asks for opens anyway (a beat must not wait for nothing): its hints wait.
	const bool bHeld = IsHeld(Lesson);
	if (bHeld && !bForced)
	{
		return EOpenResult::NotYet;
	}
	WaitingLessons.Remove(Tag);

	FOnboardingLessonRecord& Record = GetRecord(Tag);
	Record.Status = EOnboardingLessonStatus::Open;
	Record.TimesOpened++;

	// Close and struggle conditions start from scratch for this opening.
	for (const ETriggerRole Role : { ETriggerRole::Close, ETriggerRole::Struggle })
	{
		for (int32 Index = 0; Index < 16; ++Index)
		{
			ConditionWatches.Remove(OnboardingPrivate::WatchKey(Tag.GetTagName(), (int32)Role, Index));
		}
	}

	FOpenLesson& Open = OpenLessons.Add(Tag);
	Open.NextStep = 0;
	Open.bForced = bForced;
	Open.bHeld = bHeld;
	Open.NextStepAt = Now() + (Lesson->Hints.Num() > 0 ? Scaled(Lesson->Hints[0].DelaySeconds) : 0.0);

	UE_LOG(LogOnboarding, Log, TEXT("Lesson %s opened%s."), *Tag.ToString(), bForced ? TEXT(" (asked)") : TEXT(""));
	RunActions(Lesson->OnOpened, MakeContext(Tag));
	Publish(OnboardingTags::Event_Onboarding_Lesson_Opened, Tag);
	return EOpenResult::Opened;
}

void UOnboardingSubsystem::AddProof(UOnboardingLesson* Lesson)
{
	const FGameplayTag Tag = Lesson->LessonTag;
	FOnboardingLessonRecord& Record = GetRecord(Tag);

	if (Record.Status == EOnboardingLessonStatus::Learned)
	{
		Record.LastProofAt = Now();
		// A reminder on screen goes away as soon as the player does it.
		if (const FOpenLesson* Open = OpenLessons.Find(Tag); Open && Open->bReminder)
		{
			EndOpenLesson(Tag);
		}
		return;
	}
	if (Record.Status == EOnboardingLessonStatus::Dormant && !Lesson->bCountProofsBeforeOpening)
	{
		return;
	}
	Record.Proofs++;
	Record.LastProofAt = Now();
	if (Record.Proofs >= FMath::Max(1, Lesson->RequiredProofs))
	{
		Learn(Lesson, /*bForced*/ false);
	}
}

void UOnboardingSubsystem::Learn(UOnboardingLesson* Lesson, bool bForced)
{
	const FGameplayTag Tag = Lesson->LessonTag;
	FOnboardingLessonRecord& Record = GetRecord(Tag);
	if (Record.Status == EOnboardingLessonStatus::Learned)
	{
		return;
	}

	int32 HintsThisOpening = 0;
	if (const FOpenLesson* Open = OpenLessons.Find(Tag))
	{
		HintsThisOpening = Open->HintsThisOpening;
	}
	EndOpenLesson(Tag);

	Record.Status = EOnboardingLessonStatus::Learned;
	Record.bLearnedAlone = !bForced && Record.HintsGiven == 0;
	if (Record.LastProofAt < 0.0)
	{
		Record.LastProofAt = Now();
	}

	const bool bAlone = Record.bLearnedAlone; // Record may move once actions run
	UE_LOG(LogOnboarding, Log, TEXT("Lesson %s learned%s."), *Tag.ToString(), bAlone ? TEXT(" alone") : bForced ? TEXT(" (marked)") : TEXT(""));

	if (!bForced && HintMode != EOnboardingHintMode::Off && !Lesson->Acknowledge.IsEmpty() && (!Lesson->bAcknowledgeOnlyAfterHint || HintsThisOpening > 0))
	{
		Say(Lesson->Acknowledge);
	}
	RunActions(Lesson->OnLearned, MakeContext(Tag));
	Publish(OnboardingTags::Event_Onboarding_Lesson_Learned, Tag, NAME_None, bAlone ? 1.f : 0.f);
	OnLessonLearned.Broadcast(Tag, bAlone);
}

void UOnboardingSubsystem::Close(UOnboardingLesson* Lesson, bool bPublish)
{
	const FGameplayTag Tag = Lesson->LessonTag;
	EndOpenLesson(Tag);
	FOnboardingLessonRecord& Record = GetRecord(Tag);
	if (Record.Status == EOnboardingLessonStatus::Open)
	{
		Record.Status = EOnboardingLessonStatus::Dormant;
		if (bPublish)
		{
			UE_LOG(LogOnboarding, Log, TEXT("Lesson %s closed (its moment passed)."), *Tag.ToString());
			Publish(OnboardingTags::Event_Onboarding_Lesson_Closed, Tag);
		}
	}
}

void UOnboardingSubsystem::Struggle(UOnboardingLesson* Lesson)
{
	FOpenLesson* Open = OpenLessons.Find(Lesson->LessonTag);
	if (!Open || Open->bReminder)
	{
		return;
	}
	if (Now() - Open->LastStruggleAt < GetDefault<UOnboardingSettings>()->MinSecondsBetweenStruggleSteps)
	{
		return;
	}
	Open->LastStruggleAt = Now();
	Open->NextStepAt = FMath::Min(Open->NextStepAt, Now());
}

void UOnboardingSubsystem::TryReminder(UOnboardingLesson* Lesson)
{
	const FGameplayTag Tag = Lesson->LessonTag;
	FOnboardingLessonRecord& Record = GetRecord(Tag);
	if (Lesson->ReminderAfterSeconds <= 0.f || Record.RemindersGiven >= Lesson->MaxReminders || HintMode == EOnboardingHintMode::Off
		|| OpenLessons.Contains(Tag) || IsQuiet(Lesson) || IsHeld(Lesson))
	{
		return;
	}
	if (Record.LastProofAt >= 0.0 && Now() - Record.LastProofAt < Lesson->ReminderAfterSeconds)
	{
		return;
	}
	Record.RemindersGiven++;
	FOpenLesson& Open = OpenLessons.Add(Tag);
	Open.bReminder = true;
	Open.ReminderEndsAt = Now() + (Lesson->Reminder.ScreenSeconds > 0.f ? Lesson->Reminder.ScreenSeconds : 10.f);
	// GiveStep runs actions last: Open and Record must not be used after it.
	if (GiveStep(Lesson, Open, Lesson->Reminder, INDEX_NONE))
	{
		UE_LOG(LogOnboarding, Log, TEXT("Lesson %s: reminder."), *Tag.ToString());
	}
	else
	{
		GetRecord(Tag).RemindersGiven--;
		EndOpenLesson(Tag);
	}
}

bool UOnboardingSubsystem::IsQuiet(const UOnboardingLesson* Lesson) const
{
	return Now() < QuietUntil && !(Lesson && Lesson->bIgnoreQuiet);
}

bool UOnboardingSubsystem::GiveStep(UOnboardingLesson* Lesson, FOpenLesson& Open, const FOnboardingHintStep& Step, int32 StepIndex)
{
	const FGameplayTag Tag = Lesson->LessonTag;
	if (HintMode == EOnboardingHintMode::Off)
	{
		return true; // nothing to give, the ladder still moves on
	}
	if (Open.bHeld || IsQuiet(Lesson))
	{
		return false;
	}
	if (Open.HintsThisOpening == 0 && !Open.bForced && !Lesson->bIgnoreQuiet && LastHintLesson != Tag
		&& Now() - LastHintAt < GetDefault<UOnboardingSettings>()->MinSecondsBetweenLessons)
	{
		return false;
	}
	if (!Step.Line.IsEmpty() && Now() - LastLineAt < GetDefault<UOnboardingSettings>()->MinSecondsBetweenLines)
	{
		return false;
	}

	if (!Step.Line.IsEmpty())
	{
		Say(Step.Line);
	}
	if (HintMode == EOnboardingHintMode::Full && !Step.ScreenText.IsEmpty())
	{
		UInputAction* Action = Step.InputAction.LoadSynchronous();
		Open.bHasScreenHint = true;
		Open.ScreenHint.LessonTag = Tag;
		Open.ScreenHint.InputAction = Action;
		Open.ScreenHint.Text = FormatHintText(Step.ScreenText, Action);
		Open.ScreenHintUntil = Step.ScreenSeconds > 0.f ? Now() + Step.ScreenSeconds : 0.0;
	}
	for (const FGameplayTag& Anchor : Step.HighlightAnchors)
	{
		Open.Highlights.AddTag(Anchor);
		SetAnchorHighlighted(Anchor, true, Tag.GetTagName());
	}
	Open.HintsThisOpening++;
	LastHintLesson = Tag;
	LastHintAt = Now();
	GetRecord(Tag).HintsGiven++;
	RefreshScreenHint();

	// Last: actions and the event may open or end lessons (Open must not be used after this).
	RunActions(Step.Actions, MakeContext(Tag));
	Publish(OnboardingTags::Event_Onboarding_Lesson_Hint, Tag, NAME_None, (float)StepIndex);
	return true;
}

void UOnboardingSubsystem::EndOpenLesson(FGameplayTag LessonTag)
{
	FOpenLesson Open;
	if (!OpenLessons.RemoveAndCopyValue(LessonTag, Open))
	{
		return;
	}
	// Hint steps and Highlight actions of this lesson both own their highlights by the lesson's name.
	ClearHighlightsOf(LessonTag.GetTagName());
	RefreshScreenHint();
}

void UOnboardingSubsystem::TickLessons()
{
	TArray<FGameplayTag> Open;
	OpenLessons.GetKeys(Open);
	bool bHintChanged = false;
	for (const FGameplayTag& Tag : Open)
	{
		UOnboardingLesson* Lesson = FindLessonMutable(Tag);
		FOpenLesson* State = OpenLessons.Find(Tag);
		if (!Lesson || !State)
		{
			EndOpenLesson(Tag);
			continue;
		}
		if (State->bReminder)
		{
			if (Now() >= State->ReminderEndsAt)
			{
				EndOpenLesson(Tag);
			}
			continue;
		}
		if (State->bHasScreenHint && State->ScreenHintUntil > 0.0 && Now() >= State->ScreenHintUntil)
		{
			State->bHasScreenHint = false;
			bHintChanged = true;
		}
		if (Now() < State->NextStepAt)
		{
			continue;
		}

		const int32 NumSteps = Lesson->Hints.Num();
		if (State->NextStep < NumSteps)
		{
			const int32 StepIndex = State->NextStep;
			if (GiveStep(Lesson, *State, Lesson->Hints[StepIndex], StepIndex))
			{
				// GiveStep may run actions that end this lesson: look it up again.
				if (FOpenLesson* After = OpenLessons.Find(Tag))
				{
					After->NextStep = StepIndex + 1;
					After->NextStepAt = Now() + (After->NextStep < NumSteps ? Scaled(Lesson->Hints[After->NextStep].DelaySeconds) : Scaled(Lesson->RepeatLastStepSeconds));
				}
			}
			else
			{
				State->NextStepAt = Now() + 1.0;
			}
		}
		else if (NumSteps > 0 && Lesson->RepeatLastStepSeconds > 0.f && State->Repeats < Lesson->MaxRepeats)
		{
			if (GiveStep(Lesson, *State, Lesson->Hints.Last(), NumSteps - 1))
			{
				if (FOpenLesson* After = OpenLessons.Find(Tag))
				{
					After->Repeats++;
					After->NextStepAt = Now() + Scaled(Lesson->RepeatLastStepSeconds);
				}
			}
			else
			{
				State->NextStepAt = Now() + 1.0;
			}
		}
		else
		{
			State->NextStepAt = TNumericLimits<double>::Max();
		}
	}
	if (bHintChanged)
	{
		RefreshScreenHint();
	}
}

void UOnboardingSubsystem::RefreshScreenHint()
{
	FGameplayTag Best;
	int32 BestPriority = TNumericLimits<int32>::Lowest();
	for (const TPair<FGameplayTag, FOpenLesson>& Pair : OpenLessons)
	{
		if (!Pair.Value.bHasScreenHint || Pair.Value.bHeld)
		{
			continue;
		}
		const UOnboardingLesson* Lesson = FindLesson(Pair.Key);
		const int32 Priority = Lesson ? Lesson->Priority : 0;
		if (!Best.IsValid() || Priority > BestPriority)
		{
			Best = Pair.Key;
			BestPriority = Priority;
		}
	}

	if (Best.IsValid())
	{
		const FOnboardingScreenHint& Hint = OpenLessons[Best].ScreenHint;
		ShownHintLesson = Best;
		OnScreenHintChanged.Broadcast(true, Hint);
	}
	else if (ShownHintLesson.IsValid())
	{
		ShownHintLesson = FGameplayTag();
		OnScreenHintChanged.Broadcast(false, FOnboardingScreenHint());
	}
}

bool UOnboardingSubsystem::GetScreenHint(FOnboardingScreenHint& OutHint) const
{
	const FOpenLesson* Open = ShownHintLesson.IsValid() ? OpenLessons.Find(ShownHintLesson) : nullptr;
	if (Open && Open->bHasScreenHint && !Open->bHeld)
	{
		OutHint = Open->ScreenHint;
		return true;
	}
	return false;
}

FText UOnboardingSubsystem::FormatHintText(const FText& Text, const UInputAction* Action) const
{
	const FString Raw = Text.ToString();
	if (!Raw.Contains(TEXT("{")))
	{
		return Text;
	}
	FFormatNamedArguments Args;
	for (const FTextToken& Token : TextTokens)
	{
		if (Token.Owner.IsValid() && Token.Provider && Raw.Contains(TEXT("{") + Token.Token + TEXT("}")))
		{
			Args.Add(Token.Token, Token.Provider());
		}
	}
	FText KeyText = GameText::Get(TEXT("Onboarding.Key.Unbound"), LOCTEXT("KeyUnbound", "?"));
	const APawn* Pawn = GetPlayerPawn();
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	const ULocalPlayer* LocalPlayer = PC ? PC->GetLocalPlayer() : nullptr;
	const FText Named = Action && KeyNamer && KeyNamerOwner.IsValid() ? KeyNamer(Action) : FText::GetEmpty();
	if (!Named.IsEmpty())
	{
		KeyText = Named;
	}
	else if (Action && LocalPlayer)
	{
		if (const UEnhancedInputLocalPlayerSubsystem* Input = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			const TArray<FKey> Keys = Input->QueryKeysMappedToAction(Action);
			if (Keys.Num() > 0)
			{
				KeyText = PlayerDevice::GetActionKeyName(Action, Keys, PlayerDevice::IsUsingGamepad());
			}
		}
	}
	Args.Add(TEXT("Key"), KeyText);
	return FText::Format(Text, Args);
}

void UOnboardingSubsystem::RegisterTextToken(const UObject* Owner, const FString& Token, TFunction<FText()> Provider)
{
	if (Owner && Provider && !Token.IsEmpty())
	{
		TextTokens.RemoveAll([&Token](const FTextToken& Entry) { return !Entry.Owner.IsValid() || Entry.Token == Token; });
		FTextToken& Entry = TextTokens.AddDefaulted_GetRef();
		Entry.Owner = Owner;
		Entry.Token = Token;
		Entry.Provider = MoveTemp(Provider);
	}
}

void UOnboardingSubsystem::UnregisterTextTokens(const UObject* Owner)
{
	TextTokens.RemoveAll([Owner](const FTextToken& Entry) { return !Entry.Owner.IsValid() || Entry.Owner.Get() == Owner; });
	if (!KeyNamerOwner.IsValid() || KeyNamerOwner.Get() == Owner)
	{
		KeyNamerOwner.Reset();
		KeyNamer = nullptr;
	}
}

void UOnboardingSubsystem::SetKeyNamer(const UObject* Owner, TFunction<FText(const UInputAction*)> Namer)
{
	KeyNamerOwner = Owner;
	KeyNamer = MoveTemp(Namer);
}

// --- Anchors ----------------------------------------------------------------------------------

void UOnboardingSubsystem::RegisterAnchor(UOnboardingAnchorComponent* Anchor)
{
	if (!Anchor || !Anchor->AnchorTag.IsValid())
	{
		return;
	}
	Anchors.FindOrAdd(Anchor->AnchorTag).AddUnique(Anchor);
	if (const TSet<FName>* Owners = HighlightOwners.Find(Anchor->AnchorTag); Owners && Owners->Num() > 0)
	{
		Anchor->SetHighlighted(true);
	}
}

void UOnboardingSubsystem::UnregisterAnchor(UOnboardingAnchorComponent* Anchor)
{
	if (Anchor)
	{
		if (TArray<TWeakObjectPtr<UOnboardingAnchorComponent>>* List = Anchors.Find(Anchor->AnchorTag))
		{
			List->Remove(Anchor);
		}
	}
}

UOnboardingAnchorComponent* UOnboardingSubsystem::FindAnchor(FGameplayTag AnchorTag) const
{
	for (const TPair<FGameplayTag, TArray<TWeakObjectPtr<UOnboardingAnchorComponent>>>& Pair : Anchors)
	{
		if (!Pair.Key.MatchesTag(AnchorTag))
		{
			continue;
		}
		for (const TWeakObjectPtr<UOnboardingAnchorComponent>& Weak : Pair.Value)
		{
			if (UOnboardingAnchorComponent* Anchor = Weak.Get())
			{
				return Anchor;
			}
		}
	}
	return nullptr;
}

void UOnboardingSubsystem::SetAnchorHighlighted(FGameplayTag AnchorTag, bool bOn, FName Owner)
{
	if (!AnchorTag.IsValid())
	{
		return;
	}
	TSet<FName>& Owners = HighlightOwners.FindOrAdd(AnchorTag);
	if (bOn)
	{
		Owners.Add(Owner);
	}
	else
	{
		Owners.Remove(Owner);
	}
	const bool bLit = Owners.Num() > 0;
	for (TPair<FGameplayTag, TArray<TWeakObjectPtr<UOnboardingAnchorComponent>>>& Pair : Anchors)
	{
		if (!Pair.Key.MatchesTag(AnchorTag))
		{
			continue;
		}
		for (const TWeakObjectPtr<UOnboardingAnchorComponent>& Weak : Pair.Value)
		{
			if (UOnboardingAnchorComponent* Anchor = Weak.Get())
			{
				Anchor->SetHighlighted(bLit);
			}
		}
	}
}

// --- Scenario ---------------------------------------------------------------------------------

void UOnboardingSubsystem::StartScenario(UOnboardingScenario* NewScenario)
{
	if (!NewScenario || !GetDefault<UOnboardingSettings>()->bEnabled)
	{
		return;
	}
	if (Scenario && Data.ScenarioStatus == EOnboardingScenarioStatus::Running && bBeatActive)
	{
		UE_LOG(LogOnboarding, Log, TEXT("Scenario %s replaced by %s."), *Scenario->GetName(), *NewScenario->GetName());
	}
	Scenario = NewScenario;
	Data.Scenario = FSoftObjectPath(NewScenario);
	Data.ScenarioStatus = EOnboardingScenarioStatus::Running;
	Data.BeatIndex = 0;
	Data.bBeatBegun = false;
	bBeatActive = false;
	NextBeatAt = -1.0;
	FirstPlayCheckAt = -1.0;

	UE_LOG(LogOnboarding, Log, TEXT("Scenario %s started (%d beats)."), *NewScenario->GetName(), NewScenario->Beats.Num());
	Publish(OnboardingTags::Event_Onboarding_Scenario_Started, FGameplayTag(), NewScenario->ScenarioId);
	if (PlayerComponent.IsValid())
	{
		StartBeat(0);
	}
}

bool UOnboardingSubsystem::StartScenarioById(FName ScenarioId)
{
	for (UOnboardingScenario* Candidate : Scenarios)
	{
		if (Candidate && (Candidate->ScenarioId == ScenarioId || Candidate->GetFName() == ScenarioId))
		{
			StartScenario(Candidate);
			return true;
		}
	}
	UE_LOG(LogOnboarding, Warning, TEXT("No scenario %s."), *ScenarioId.ToString());
	return false;
}

void UOnboardingSubsystem::SkipScenario()
{
	if (!Scenario || Data.ScenarioStatus != EOnboardingScenarioStatus::Running)
	{
		return;
	}
	for (int32 Index = Data.BeatIndex; Index < Scenario->Beats.Num(); ++Index)
	{
		const FOnboardingBeat& Beat = Scenario->Beats[Index];
		const FOnboardingContext Context = MakeContext(FGameplayTag(), Beat.BeatId);
		const bool bAlreadyStarted = Index == Data.BeatIndex && Data.bBeatBegun;
		if (!bAlreadyStarted)
		{
			RunActions(Beat.OnStarted, Context, ERunFor::Skip);
		}
		RunActions(Beat.OnCompleted, Context, ERunFor::Skip);
	}
	// The player knows: no lesson keeps talking.
	TArray<FGameplayTag> Open;
	OpenLessons.GetKeys(Open);
	for (const FGameplayTag& Tag : Open)
	{
		if (UOnboardingLesson* Lesson = FindLessonMutable(Tag))
		{
			Close(Lesson, /*bPublish*/ false);
		}
	}
	ClearHighlightsOf(TEXT("Beat"));
	CompleteScenario(/*bSkipped*/ true);
}

void UOnboardingSubsystem::ForceCompleteBeat()
{
	if (bBeatActive)
	{
		CompleteBeat(/*bGaveUp*/ true);
	}
	else if (Scenario && Data.ScenarioStatus == EOnboardingScenarioStatus::Running)
	{
		NextBeatAt = Now();
	}
}

const FOnboardingBeat* UOnboardingSubsystem::GetCurrentBeat() const
{
	return Scenario && Scenario->Beats.IsValidIndex(Data.BeatIndex) ? &Scenario->Beats[Data.BeatIndex] : nullptr;
}

FName UOnboardingSubsystem::GetCurrentBeatId() const
{
	const FOnboardingBeat* Beat = bBeatActive ? GetCurrentBeat() : nullptr;
	return Beat ? Beat->BeatId : NAME_None;
}

bool UOnboardingSubsystem::IsScenarioRunning() const
{
	return Scenario && Data.ScenarioStatus == EOnboardingScenarioStatus::Running;
}

bool UOnboardingSubsystem::HasReachedBeat(FName BeatId) const
{
	if (!IsScenarioRunning())
	{
		return true;
	}
	const int32 Index = Scenario->Beats.IndexOfByPredicate([BeatId](const FOnboardingBeat& Beat) { return Beat.BeatId == BeatId; });
	return Index == INDEX_NONE || Data.BeatIndex >= Index;
}

void UOnboardingSubsystem::StartBeat(int32 Index)
{
	if (!Scenario)
	{
		return;
	}
	if (!Scenario->Beats.IsValidIndex(Index))
	{
		CompleteScenario(/*bSkipped*/ false);
		return;
	}
	Data.BeatIndex = Index;
	Data.bBeatBegun = true;
	bBeatActive = true;
	Data.bBeatTriggerFired = false;
	NextBeatAt = -1.0;
	Data.BeatStartedAt = Now();

	// Conditions of the previous beat must not fire this one.
	const FString BeatRole = FString::Printf(TEXT("/%d/"), (int32)ETriggerRole::Beat);
	for (TPair<FName, FConditionWatch>& Pair : ConditionWatches)
	{
		if (Pair.Key.ToString().Contains(BeatRole))
		{
			Pair.Value = FConditionWatch();
		}
	}

	const FOnboardingBeat& Beat = Scenario->Beats[Index];
	UE_LOG(LogOnboarding, Log, TEXT("Beat %d/%d %s started."), Index + 1, Scenario->Beats.Num(), *Beat.BeatId.ToString());
	Publish(OnboardingTags::Event_Onboarding_Beat_Started, FGameplayTag(), Beat.BeatId);
	OnBeatStarted.Broadcast(Beat.BeatId);
	RunActions(Beat.OnStarted, MakeContext(FGameplayTag(), Beat.BeatId));
	OpenBeatLessons();
}

void UOnboardingSubsystem::OpenBeatLessons()
{
	if (const FOnboardingBeat* Beat = bBeatActive ? GetCurrentBeat() : nullptr)
	{
		for (const FGameplayTag& LessonTag : Beat->Lessons)
		{
			OpenLesson(LessonTag);
		}
	}
}

void UOnboardingSubsystem::StartOrResumeBeat()
{
	const FOnboardingBeat* Beat = GetCurrentBeat();
	if (!Data.bBeatBegun || !Beat)
	{
		StartBeat(Data.BeatIndex);
		return;
	}
	// What this beat said and did stays done; its clock and what it saw happen are in the save.
	bBeatActive = true;
	NextBeatAt = -1.0;
	UE_LOG(LogOnboarding, Log, TEXT("Beat %s goes on."), *Beat->BeatId.ToString());
	RunActions(Beat->OnStarted, MakeContext(FGameplayTag(), Beat->BeatId), ERunFor::Resume);
	OpenBeatLessons();
}

void UOnboardingSubsystem::TickScenario()
{
	if (!Scenario || Data.ScenarioStatus != EOnboardingScenarioStatus::Running)
	{
		return;
	}
	if (!bBeatActive)
	{
		if (NextBeatAt >= 0.0 && Now() >= NextBeatAt)
		{
			StartOrResumeBeat();
		}
		return;
	}

	const FOnboardingBeat* Beat = GetCurrentBeat();
	if (!Beat)
	{
		CompleteScenario(/*bSkipped*/ false);
		return;
	}
	const double Elapsed = Now() - Data.BeatStartedAt;
	if (Beat->MaxSeconds > 0.f && Elapsed >= Beat->MaxSeconds)
	{
		CompleteBeat(/*bGaveUp*/ true);
		return;
	}
	if (Elapsed < Beat->MinSeconds)
	{
		return;
	}
	if (Beat->bWaitForLessons)
	{
		for (const FGameplayTag& LessonTag : Beat->Lessons)
		{
			if (!IsLessonDone(LessonTag))
			{
				return;
			}
		}
	}
	const bool bHasUsableTrigger = Beat->CompleteWhen.ContainsByPredicate([](const FOnboardingTrigger& T) { return T.IsUsable(); });
	if (bHasUsableTrigger && !Data.bBeatTriggerFired)
	{
		return;
	}
	CompleteBeat(/*bGaveUp*/ false);
}

void UOnboardingSubsystem::CompleteBeat(bool bGaveUp)
{
	const FOnboardingBeat* Beat = GetCurrentBeat();
	bBeatActive = false;
	if (!Beat)
	{
		CompleteScenario(/*bSkipped*/ false);
		return;
	}
	const FName BeatId = Beat->BeatId;
	const float DelayAfter = Beat->DelayAfter;
	UE_LOG(LogOnboarding, Log, TEXT("Beat %s completed%s."), *BeatId.ToString(), bGaveUp ? TEXT(" (stopped waiting)") : TEXT(""));

	ClearHighlightsOf(TEXT("Beat"));
	RunActions(Beat->OnCompleted, MakeContext(FGameplayTag(), BeatId));
	Publish(OnboardingTags::Event_Onboarding_Beat_Completed, FGameplayTag(), BeatId, bGaveUp ? 1.f : 0.f);

	// An action may have started another scenario.
	if (Data.ScenarioStatus != EOnboardingScenarioStatus::Running || bBeatActive)
	{
		return;
	}
	Data.BeatIndex++;
	Data.bBeatBegun = false;
	NextBeatAt = Now() + DelayAfter;
}

void UOnboardingSubsystem::CompleteScenario(bool bSkipped)
{
	if (!Scenario)
	{
		return;
	}
	bBeatActive = false;
	NextBeatAt = -1.0;
	Data.ScenarioStatus = bSkipped ? EOnboardingScenarioStatus::Skipped : EOnboardingScenarioStatus::Completed;
	Data.FinishedScenarios.AddUnique(FSoftObjectPath(Scenario));
	ClearHighlightsOf(TEXT("Beat"));
	UE_LOG(LogOnboarding, Log, TEXT("Scenario %s %s."), *Scenario->GetName(), bSkipped ? TEXT("skipped") : TEXT("completed"));
	Publish(OnboardingTags::Event_Onboarding_Scenario_Completed, FGameplayTag(), Scenario->ScenarioId, bSkipped ? 1.f : 0.f);
}

void UOnboardingSubsystem::CheckFirstPlay()
{
	const UOnboardingSettings* Settings = GetDefault<UOnboardingSettings>();
	if (!Settings->bEnabled || Settings->FirstPlayScenario.IsNull() || Data.ScenarioStatus == EOnboardingScenarioStatus::Running)
	{
		return;
	}
	if (Data.FinishedScenarios.Contains(Settings->FirstPlayScenario.ToSoftObjectPath()))
	{
		return;
	}
	if (Settings->FirstPlayMaps.Num() > 0)
	{
		const APawn* Pawn = GetPlayerPawn();
		const UWorld* World = Pawn ? Pawn->GetWorld() : nullptr;
		if (!World)
		{
			return;
		}
		const FString MapName = UWorld::RemovePIEPrefix(World->GetMapName());
		if (!Settings->FirstPlayMaps.ContainsByPredicate([&MapName](const FString& Allowed) { return Allowed.Equals(MapName, ESearchCase::IgnoreCase); }))
		{
			return;
		}
	}
	if (UOnboardingScenario* FirstPlay = Settings->FirstPlayScenario.LoadSynchronous())
	{
		StartScenario(FirstPlay);
	}
}

// --- Lines ------------------------------------------------------------------------------------

bool UOnboardingSubsystem::Say(const FOnboardingLine& Line)
{
	if (Line.IsEmpty())
	{
		return false;
	}
	LastLineAt = Now();

	Routers.RemoveAll([](const FLineRouter& Router) { return !Router.Owner.IsValid(); });
	const TArray<FLineRouter> Snapshot = Routers;
	for (int32 Index = Snapshot.Num() - 1; Index >= 0; --Index)
	{
		if (Snapshot[Index].Route && Snapshot[Index].Route(Line))
		{
			OnLineSpoken.Broadcast(Line, true);
			return true;
		}
	}

	// No router: 2D voice and a debug subtitle.
	if (USoundBase* Voice = Line.Voice.LoadSynchronous())
	{
		if (UWorld* World = GetTickableGameObjectWorld())
		{
			UGameplayStatics::PlaySound2D(World, Voice);
		}
	}
	if (GetDefault<UOnboardingSettings>()->bDebugSubtitles && GEngine && !Line.Text.IsEmpty())
	{
		const FString Speaker = Line.SpeakerName.IsEmpty() ? Line.SpeakerId.ToString() : Line.SpeakerName.ToString();
		GEngine->AddOnScreenDebugMessage(-1, 6.f, FColor(180, 220, 255), FString::Printf(TEXT("%s : %s"), *Speaker, *Line.Text.ToString()));
	}
	OnLineSpoken.Broadcast(Line, false);
	return true;
}

void UOnboardingSubsystem::RegisterLineRouter(const UObject* Owner, TFunction<bool(const FOnboardingLine&)> Router)
{
	if (!Owner || !Router)
	{
		return;
	}
	UnregisterLineRouter(Owner);
	FLineRouter& Entry = Routers.AddDefaulted_GetRef();
	Entry.Owner = Owner;
	Entry.Route = MoveTemp(Router);
}

void UOnboardingSubsystem::UnregisterLineRouter(const UObject* Owner)
{
	Routers.RemoveAll([Owner](const FLineRouter& Router) { return !Router.Owner.IsValid() || Router.Owner.Get() == Owner; });
}

// --- Settings, helpers ------------------------------------------------------------------------

void UOnboardingSubsystem::LoadHintMode()
{
	HintMode = GetDefault<UOnboardingSettings>()->DefaultHintMode;
	int32 Saved = -1;
	if (GConfig && GConfig->GetInt(OnboardingPrivate::UserSettingsSection, OnboardingPrivate::HintModeKey, Saved, GGameUserSettingsIni)
		&& Saved >= 0 && Saved <= (int32)EOnboardingHintMode::Off)
	{
		HintMode = (EOnboardingHintMode)Saved;
	}
}

void UOnboardingSubsystem::SetHintMode(EOnboardingHintMode Mode)
{
	HintMode = Mode;
	if (GConfig)
	{
		GConfig->SetInt(OnboardingPrivate::UserSettingsSection, OnboardingPrivate::HintModeKey, (int32)Mode, GGameUserSettingsIni);
		GConfig->Flush(/*bRemoveFromCache*/ false, GGameUserSettingsIni);
	}
	if (Mode != EOnboardingHintMode::Full)
	{
		bool bChanged = false;
		for (TPair<FGameplayTag, FOpenLesson>& Pair : OpenLessons)
		{
			bChanged |= Pair.Value.bHasScreenHint;
			Pair.Value.bHasScreenHint = false;
		}
		if (bChanged)
		{
			RefreshScreenHint();
		}
	}
	UE_LOG(LogOnboarding, Log, TEXT("Hint mode: %s."), *UEnum::GetValueAsString(Mode));
}

void UOnboardingSubsystem::ClearHighlightsOf(FName Owner)
{
	TArray<FGameplayTag> Tags;
	HighlightOwners.GetKeys(Tags);
	for (const FGameplayTag& Tag : Tags)
	{
		if (HighlightOwners[Tag].Contains(Owner))
		{
			SetAnchorHighlighted(Tag, false, Owner);
		}
	}
}

float UOnboardingSubsystem::Scaled(float Seconds) const
{
	return Seconds * GetDefault<UOnboardingSettings>()->HintDelayScale;
}

FOnboardingContext UOnboardingSubsystem::MakeContext(FGameplayTag LessonTag, FName BeatId) const
{
	FOnboardingContext Context;
	Context.Subsystem = const_cast<UOnboardingSubsystem*>(this);
	Context.Player = GetPlayerPawn();
	Context.LessonTag = LessonTag;
	Context.BeatId = BeatId;
	return Context;
}

void UOnboardingSubsystem::RunActions(const TArray<TObjectPtr<UOnboardingAction>>& Actions, const FOnboardingContext& Context, ERunFor RunFor) const
{
	for (const UOnboardingAction* Action : Actions)
	{
		if (Action && (RunFor == ERunFor::Play || (RunFor == ERunFor::Skip ? Action->bRunWhenSkipped : Action->bRunWhenResumed)))
		{
			Action->Execute(Context);
		}
	}
}

void UOnboardingSubsystem::Publish(FGameplayTag EventTag, FGameplayTag LessonTag, FName Name, float Magnitude) const
{
	UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus || !EventTag.IsValid())
	{
		return;
	}
	FGameplayTagContainer Tags;
	if (LessonTag.IsValid())
	{
		Tags.AddTag(LessonTag);
	}
	const FName EventName = !Name.IsNone() ? Name : LessonTag.IsValid() ? LessonTag.GetTagName() : NAME_None;
	Bus->PublishEventWithDetails(EventTag, GetPlayerPawn(), Tags, Magnitude, EventName);
}

// --- Save and debug ---------------------------------------------------------------------------

FInstancedStruct UOnboardingSubsystem::CaptureState_Implementation() const
{
	FOnboardingSaveData Saved = Data;
	// Open lessons are saved as dormant: they open again at their next moment (or with their beat).
	for (TPair<FGameplayTag, FOnboardingLessonRecord>& Pair : Saved.Lessons)
	{
		if (Pair.Value.Status == EOnboardingLessonStatus::Open)
		{
			Pair.Value.Status = EOnboardingLessonStatus::Dormant;
		}
	}
	// A beat in progress goes on after a load; one waiting for its pause to end starts at once.
	return FInstancedStruct::Make(Saved);
}

void UOnboardingSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FOnboardingSaveData* Saved = InState.GetPtr<FOnboardingSaveData>();
	if (!Saved)
	{
		return;
	}
	TArray<FGameplayTag> Open;
	OpenLessons.GetKeys(Open);
	for (const FGameplayTag& Tag : Open)
	{
		EndOpenLesson(Tag);
	}
	ClearHighlightsOf(TEXT("Beat"));

	Data = *Saved;
	// Runtime clocks follow the play time, which the save just changed.
	ConditionWatches.Reset();
	WaitingLessons.Reset();
	QuietUntil = -1.0;
	LastLineAt = -1.0e9;
	LastHintAt = -1.0e9;
	LastHintLesson = FGameplayTag();
	NextPollAt = 0.0;
	bBeatActive = false;
	NextBeatAt = -1.0;
	FirstPlayCheckAt = -1.0;
	Scenario = Cast<UOnboardingScenario>(Data.Scenario.TryLoad());

	if (Data.ScenarioStatus == EOnboardingScenarioStatus::Running)
	{
		if (!Scenario)
		{
			UE_LOG(LogOnboarding, Warning, TEXT("Saved scenario %s not found: stopped."), *Data.Scenario.ToString());
			Data.ScenarioStatus = EOnboardingScenarioStatus::None;
		}
		else if (PlayerComponent.IsValid())
		{
			// Next tick, once the other systems have their state back: a call placed now would be wiped by theirs.
			NextBeatAt = Now();
		}
	}
	else if (PlayerComponent.IsValid())
	{
		FirstPlayCheckAt = Now() + 1.0;
	}
}

void UOnboardingSubsystem::ResetAll()
{
	FOnboardingSaveData Fresh;
	Fresh.PlaySeconds = Data.PlaySeconds;
	RestoreState_Implementation(FInstancedStruct::Make(Fresh));
}

void UOnboardingSubsystem::DumpToLog() const
{
	UE_LOG(LogOnboarding, Display, TEXT("Onboarding: mode %s, player %s, %.0f s of play, %d lesson(s), quiet %s."),
		*UEnum::GetValueAsString(HintMode), PlayerComponent.IsValid() ? TEXT("yes") : TEXT("NONE"), Data.PlaySeconds, Lessons.Num(),
		Now() < QuietUntil ? TEXT("yes") : TEXT("no"));
	if (Scenario)
	{
		const FOnboardingBeat* Beat = GetCurrentBeat();
		UE_LOG(LogOnboarding, Display, TEXT("  Scenario %s: %s, beat %d/%d %s%s"), *Scenario->GetName(), *UEnum::GetValueAsString(Data.ScenarioStatus),
			Data.BeatIndex + 1, Scenario->Beats.Num(), Beat ? *Beat->BeatId.ToString() : TEXT("-"), bBeatActive ? TEXT(" (running)") : TEXT(" (waiting)"));
	}
	TArray<FGameplayTag> Tags;
	Lessons.GetKeys(Tags);
	Tags.Sort([](const FGameplayTag& A, const FGameplayTag& B) { return A.ToString() < B.ToString(); });
	for (const FGameplayTag& Tag : Tags)
	{
		const UOnboardingLesson* Lesson = FindLesson(Tag);
		const FOnboardingLessonRecord* Record = FindRecord(Tag);
		const FOpenLesson* Open = OpenLessons.Find(Tag);
		UE_LOG(LogOnboarding, Display, TEXT("  %-40s %-8s proofs %d/%d, hints %d%s%s%s"), *Tag.ToString(),
			Record ? *UEnum::GetDisplayValueAsText(Record->Status).ToString() : TEXT("Dormant"),
			Record ? Record->Proofs : 0, Lesson ? Lesson->RequiredProofs : 1, Record ? Record->HintsGiven : 0,
			Record && Record->bLearnedAlone ? TEXT(", alone") : TEXT(""),
			Open ? *FString::Printf(TEXT(", next step %d"), Open->NextStep) : TEXT(""),
			Lesson && !Lesson->IsTeachable() ? TEXT(", NOT TEACHABLE here") : TEXT(""));
	}
}

// --- Console ----------------------------------------------------------------------------------

namespace OnboardingPrivate
{
	static FGameplayTag ParseLesson(const TArray<FString>& Args)
	{
		if (Args.Num() == 0)
		{
			return FGameplayTag();
		}
		FString Name = Args[0];
		if (!Name.StartsWith(TEXT("Onboarding.")))
		{
			Name = TEXT("Onboarding.Lesson.") + Name;
		}
		return FGameplayTag::RequestGameplayTag(FName(*Name), /*ErrorIfNotFound*/ false);
	}
}

static FAutoConsoleCommandWithWorldAndArgs GOnboardingListCommand(
	TEXT("onboarding.list"),
	TEXT("Onboarding: hint mode, scenario and beat, every lesson (status, proofs, hints)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (const UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(World))
		{
			Onboarding->DumpToLog();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GOnboardingOpenCommand(
	TEXT("onboarding.open"),
	TEXT("onboarding.open <Lesson> (Flashlight or Onboarding.Lesson.Flashlight): teaches it now."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(World))
		{
			Onboarding->OpenLesson(OnboardingPrivate::ParseLesson(Args));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GOnboardingLearnCommand(
	TEXT("onboarding.learn"),
	TEXT("onboarding.learn <Lesson>: marks it as learned."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(World))
		{
			Onboarding->LearnLesson(OnboardingPrivate::ParseLesson(Args));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GOnboardingResetCommand(
	TEXT("onboarding.reset"),
	TEXT("Forgets every lesson and scenario (the first play scenario starts again)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(World))
		{
			Onboarding->ResetAll();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GOnboardingStartCommand(
	TEXT("onboarding.start"),
	TEXT("onboarding.start <ScenarioId or asset name>."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(World); Onboarding && Args.Num() > 0)
		{
			Onboarding->StartScenarioById(FName(*Args[0]));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GOnboardingSkipCommand(
	TEXT("onboarding.skip"),
	TEXT("Skips the running scenario."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(World))
		{
			Onboarding->SkipScenario();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GOnboardingNextCommand(
	TEXT("onboarding.next"),
	TEXT("Ends the current scenario beat now."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(World))
		{
			Onboarding->ForceCompleteBeat();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GOnboardingModeCommand(
	TEXT("onboarding.mode"),
	TEXT("onboarding.mode full|diegetic|off: how much help the player gets."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(World);
		if (!Onboarding || Args.Num() == 0)
		{
			return;
		}
		const FString& Mode = Args[0];
		Onboarding->SetHintMode(Mode.Equals(TEXT("off"), ESearchCase::IgnoreCase) ? EOnboardingHintMode::Off
			: Mode.Equals(TEXT("diegetic"), ESearchCase::IgnoreCase) ? EOnboardingHintMode::Diegetic : EOnboardingHintMode::Full);
	}));

#undef LOCTEXT_NAMESPACE
