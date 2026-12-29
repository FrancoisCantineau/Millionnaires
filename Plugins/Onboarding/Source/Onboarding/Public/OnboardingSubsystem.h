#pragma once

#include "CoreMinimal.h"
#include "Core/GameplayEventContext.h"
#include "Core/ISaveable.h"
#include "OnboardingTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "OnboardingSubsystem.generated.h"

class UOnboardingAction;
class UOnboardingAnchorComponent;
class UOnboardingLesson;
class UOnboardingPlayerComponent;
class UOnboardingScenario;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnOnboardingLineSpoken, const FOnboardingLine&, Line, bool, bRouted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnOnboardingScreenHintChanged, bool, bVisible, const FOnboardingScreenHint&, Hint);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnOnboardingLessonLearned, FGameplayTag, LessonTag, bool, bLearnedAlone);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOnboardingBeatChanged, FName, BeatId);

/**
 * Teaches the game: lessons (UOnboardingLesson, found automatically), their hint ladders, the
 * scenario of the opening hour (UOnboardingScenario). Listens to the whole event bus and to the
 * inputs the player pawn forwards (UOnboardingPlayerComponent). Saved (global record "Onboarding");
 * the hint mode is a player preference, saved in the user settings.
 *
 * Voices: bridges register a line router (RegisterLineRouter) that sends lines to their speakers
 * (the ship radio, an intercom box). A line no router takes is played in 2D and given to
 * OnLineSpoken for a subtitle widget.
 */
UCLASS()
class ONBOARDING_API UOnboardingSubsystem : public UGameInstanceSubsystem, public FTickableGameObject, public ISaveable
{
	GENERATED_BODY()

public:
	static UOnboardingSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	//~ FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }
	virtual bool IsTickableInEditor() const override { return false; }

	// --- Player ---

	void RegisterPlayer(UOnboardingPlayerComponent* Component);
	void UnregisterPlayer(UOnboardingPlayerComponent* Component);

	UFUNCTION(BlueprintPure, Category = "Onboarding")
	APawn* GetPlayerPawn() const;

	/** An input the player pressed (once per press). */
	void NotifyInput(FGameplayTag InputTag);

	// --- Anchors ---

	void RegisterAnchor(UOnboardingAnchorComponent* Anchor);
	void UnregisterAnchor(UOnboardingAnchorComponent* Anchor);

	/** First anchor with this tag (or a child tag), or null. */
	UFUNCTION(BlueprintPure, Category = "Onboarding")
	UOnboardingAnchorComponent* FindAnchor(FGameplayTag AnchorTag) const;

	/** Highlights are counted per owner (a lesson, a beat): an anchor stops blinking when nobody wants it any more. */
	void SetAnchorHighlighted(FGameplayTag AnchorTag, bool bOn, FName Owner);

	/** Every highlight Owner asked for stops. */
	void ClearHighlightsOf(FName Owner);

	// --- Lessons ---

	UFUNCTION(BlueprintCallable, Category = "Onboarding", meta = (Categories = "Onboarding.Lesson"))
	void OpenLesson(FGameplayTag LessonTag);

	UFUNCTION(BlueprintCallable, Category = "Onboarding", meta = (Categories = "Onboarding.Lesson"))
	void LearnLesson(FGameplayTag LessonTag);

	UFUNCTION(BlueprintPure, Category = "Onboarding", meta = (Categories = "Onboarding.Lesson"))
	bool IsLessonLearned(FGameplayTag LessonTag) const;

	UFUNCTION(BlueprintPure, Category = "Onboarding", meta = (Categories = "Onboarding.Lesson"))
	EOnboardingLessonStatus GetLessonStatus(FGameplayTag LessonTag) const;

	/** Learned, or impossible in this build (no usable proof, no asset). */
	bool IsLessonDone(FGameplayTag LessonTag) const;

	const UOnboardingLesson* FindLesson(FGameplayTag LessonTag) const;

	/** Every lesson found, for a "what I know" page. */
	UFUNCTION(BlueprintPure, Category = "Onboarding")
	TArray<UOnboardingLesson*> GetLessons() const;

	// --- Scenario ---

	UFUNCTION(BlueprintCallable, Category = "Onboarding")
	void StartScenario(UOnboardingScenario* NewScenario);

	/** By ScenarioId or asset name. */
	UFUNCTION(BlueprintCallable, Category = "Onboarding")
	bool StartScenarioById(FName ScenarioId);

	/** The player knows the game: every remaining beat runs its Run When Skipped actions, open lessons close. */
	UFUNCTION(BlueprintCallable, Category = "Onboarding")
	void SkipScenario();

	/** Debug: ends the current beat now. */
	void ForceCompleteBeat();

	UFUNCTION(BlueprintPure, Category = "Onboarding")
	FName GetCurrentBeatId() const;

	UFUNCTION(BlueprintPure, Category = "Onboarding")
	bool IsScenarioRunning() const;

	// --- Lines ---

	/** Says a line now (through a router or in 2D). False if empty. */
	UFUNCTION(BlueprintCallable, Category = "Onboarding")
	bool Say(const FOnboardingLine& Line);

	/** Router: returns true when it took the line. Bound to Owner's lifetime. Last registered is asked first. */
	void RegisterLineRouter(const UObject* Owner, TFunction<bool(const FOnboardingLine&)> Router);
	void UnregisterLineRouter(const UObject* Owner);

	// --- Settings ---

	UFUNCTION(BlueprintCallable, Category = "Onboarding")
	void SetHintMode(EOnboardingHintMode Mode);

	UFUNCTION(BlueprintPure, Category = "Onboarding")
	EOnboardingHintMode GetHintMode() const { return HintMode; }

	// --- Misc ---

	FOnboardingContext MakeContext(FGameplayTag LessonTag = FGameplayTag(), FName BeatId = NAME_None) const;

	UFUNCTION(BlueprintPure, Category = "Onboarding")
	double GetPlaySeconds() const { return Data.PlaySeconds; }

	UPROPERTY(BlueprintAssignable, Category = "Onboarding")
	FOnOnboardingLineSpoken OnLineSpoken;

	UPROPERTY(BlueprintAssignable, Category = "Onboarding")
	FOnOnboardingScreenHintChanged OnScreenHintChanged;

	UPROPERTY(BlueprintAssignable, Category = "Onboarding")
	FOnOnboardingLessonLearned OnLessonLearned;

	UPROPERTY(BlueprintAssignable, Category = "Onboarding")
	FOnOnboardingBeatChanged OnBeatStarted;

	/** The hint currently shown, if any (for a widget created late). */
	bool GetScreenHint(FOnboardingScreenHint& OutHint) const;

	/** A bridge draws the hints (a HUD reading GetScreenHint): no debug text without a hint widget. */
	void SetScreenHintsDrawnElsewhere(bool bElsewhere) { bHintsDrawnElsewhere = bElsewhere; }
	bool AreScreenHintsDrawnElsewhere() const { return bHintsDrawnElsewhere; }

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

	/** Forgets everything (lessons and scenarios). */
	void ResetAll();

	/** Debug (onboarding.list). */
	void DumpToLog() const;

private:
	bool bHintsDrawnElsewhere = false;

	enum class ETriggerRole : uint8 { Opportunity, Proof, Struggle, Close, Beat };

	struct FOpenLesson
	{
		int32 NextStep = 0;
		double NextStepAt = 0.0;
		int32 Repeats = 0;
		int32 HintsThisOpening = 0;
		double LastStruggleAt = -1.0e9;
		/** A short-lived reminder on a learned lesson (no ladder). */
		bool bReminder = false;
		double ReminderEndsAt = 0.0;
		bool bHasScreenHint = false;
		/** 0 = until the lesson ends. */
		double ScreenHintUntil = 0.0;
		FOnboardingScreenHint ScreenHint;
		FGameplayTagContainer Highlights;
	};

	struct FLineRouter
	{
		TWeakObjectPtr<const UObject> Owner;
		TFunction<bool(const FOnboardingLine&)> Route;
	};

	struct FConditionWatch
	{
		double TrueSince = -1.0;
		bool bFired = false;
	};

	UFUNCTION()
	void HandleBusEvent(const FEventContext& Context);

	void ProcessEvent(const FEventContext& Context);
	void ProcessInput(FGameplayTag InputTag);
	/** True if Context was a Request.Onboarding.* event (handled). */
	bool HandleRequest(const FEventContext& Context);
	void FlushPending();
	/** A trigger of Lesson (or of the current beat, Lesson null) fired. */
	void OnTriggerFired(UOnboardingLesson* Lesson, ETriggerRole Role);

	void LoadAssets();
	UOnboardingLesson* FindLessonMutable(FGameplayTag LessonTag) const;
	FOnboardingLessonRecord& GetRecord(FGameplayTag LessonTag);
	const FOnboardingLessonRecord* FindRecord(FGameplayTag LessonTag) const;

	bool TryOpen(UOnboardingLesson* Lesson, bool bForced);
	void AddProof(UOnboardingLesson* Lesson);
	void Learn(UOnboardingLesson* Lesson, bool bForced);
	void Close(UOnboardingLesson* Lesson, bool bPublish);
	void Struggle(UOnboardingLesson* Lesson);
	void TryReminder(UOnboardingLesson* Lesson);
	/** Gives a step now. False if it must wait (a line too close to the last one, quiet). */
	bool GiveStep(UOnboardingLesson* Lesson, FOpenLesson& Open, const FOnboardingHintStep& Step, int32 StepIndex);
	void EndOpenLesson(FGameplayTag LessonTag);
	void TickLessons();
	void PollConditions();
	void RefreshScreenHint();
	FText FormatHintText(const FText& Text, const UInputAction* Action) const;
	bool IsQuiet(const UOnboardingLesson* Lesson) const;

	void RunActions(const TArray<TObjectPtr<UOnboardingAction>>& Actions, const FOnboardingContext& Context, bool bSkipping = false) const;

	void StartBeat(int32 Index);
	void TickScenario();
	void CompleteBeat(bool bGaveUp);
	void CompleteScenario(bool bSkipped);
	const struct FOnboardingBeat* GetCurrentBeat() const;
	void CheckFirstPlay();

	void Publish(FGameplayTag EventTag, FGameplayTag LessonTag, FName Name = NAME_None, float Magnitude = 0.f) const;
	double Now() const { return Data.PlaySeconds; }
	float Scaled(float Seconds) const;
	void LoadHintMode();

	FOnboardingSaveData Data;

	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<UOnboardingLesson>> Lessons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UOnboardingScenario>> Scenarios;

	UPROPERTY(Transient)
	TObjectPtr<UOnboardingScenario> Scenario;

	TMap<FGameplayTag, FOpenLesson> OpenLessons;
	TMap<FName, FConditionWatch> ConditionWatches;
	TMap<FGameplayTag, TArray<TWeakObjectPtr<UOnboardingAnchorComponent>>> Anchors;
	TMap<FGameplayTag, TSet<FName>> HighlightOwners;
	TArray<FLineRouter> Routers;
	TArray<FEventContext> PendingEvents;
	TArray<FGameplayTag> PendingInputs;

	TWeakObjectPtr<UOnboardingPlayerComponent> PlayerComponent;
	FGameplayTag ShownHintLesson;
	TSet<FName> QuietEventNames;

	EOnboardingHintMode HintMode = EOnboardingHintMode::Full;
	double QuietUntil = -1.0;
	double LastLineAt = -1.0e9;
	double NextPollAt = 0.0;
	double FirstPlayCheckAt = -1.0;
	double BeatStartedAt = 0.0;
	double NextBeatAt = -1.0;
	bool bBeatActive = false;
	bool bBeatTriggerFired = false;
	bool bProcessing = false;
	bool bInitialized = false;
};
