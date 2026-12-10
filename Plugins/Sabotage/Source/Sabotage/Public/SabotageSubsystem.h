#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "GameplayTagContainer.h"
#include "SabotageTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SabotageSubsystem.generated.h"

class ASabotageSite;
class USabotageCase;
struct FEventContext;
struct FSabotageActSpec;
struct FSabotageSuspect;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSabotageCaseChanged);

/**
 * The investigation: who the culprit is, the acts on the game clock, what the player knows.
 * Saved (global record "Sabotage").
 *
 * Flow of an act: Preparing at a site (the culprit is away from where it should be, the player
 * can catch it there) -> Committed (bridges make it a real problem, a clue is left at the site)
 * -> next act sooner and sooner. The player reveals the culprit's traits (clues, catching it,
 * documents), records alibis, hears testimonies (liars frame others), then accuses.
 *
 * Board widgets bind OnCaseChanged and read GetKnownSuspects / GetSuspectStatus / GetFacts /
 * GetTestimonies / GetNotes. Console: sabotage.*
 */
UCLASS()
class SABOTAGE_API USabotageSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static USabotageSubsystem* Get(const UObject* WorldContextObject);

	// ---- Case ----

	/** Starts a new investigation (forgets the previous one). ForcedCulprit: None = picked at random. */
	UFUNCTION(BlueprintCallable, Category = "Sabotage")
	bool StartCase(USabotageCase* Case, FName ForcedCulprit = NAME_None);

	/** Starts the Default Case of the settings if auto start is on and nothing was started yet. */
	void EnsureCaseStarted();

	/** Stops the acts and forgets everything. */
	UFUNCTION(BlueprintCallable, Category = "Sabotage")
	void StopCase();

	UFUNCTION(BlueprintPure, Category = "Sabotage")
	USabotageCase* GetCase() const;

	/** A case is running (not solved, not lost). */
	UFUNCTION(BlueprintPure, Category = "Sabotage")
	bool IsCaseActive() const { return Data.bActive && !Data.bSolved && !Data.bLost; }

	UFUNCTION(BlueprintPure, Category = "Sabotage")
	bool IsSolved() const { return Data.bSolved; }

	UFUNCTION(BlueprintPure, Category = "Sabotage")
	bool IsLost() const { return Data.bLost; }

	/** The culprit once solved or lost (None before: use DebugGetCulprit for tests). */
	UFUNCTION(BlueprintPure, Category = "Sabotage")
	FName GetRevealedCulprit() const { return (Data.bSolved || Data.bLost) ? Data.CulpritId : NAME_None; }

	/** Spoiler, for bridges and debug tools only. */
	FName DebugGetCulprit() const { return Data.CulpritId; }

	// ---- Acts ----

	UFUNCTION(BlueprintPure, Category = "Sabotage")
	FSabotageAct GetCurrentAct() const { return Data.CurrentAct; }

	UFUNCTION(BlueprintPure, Category = "Sabotage")
	int32 GetActsDone() const { return Data.ActsDone; }

	/** Game clock time of the next act's preparation (-1 if none planned). */
	UFUNCTION(BlueprintPure, Category = "Sabotage")
	double GetNextActTime() const;

	/** True while SuspectId is the culprit and away preparing an act (a bridge hides it, it does
	 *  not answer its door...). */
	UFUNCTION(BlueprintPure, Category = "Sabotage")
	bool IsSuspectAway(FName SuspectId) const;

	/** Starts preparing the next act now (debug, scripted beat). */
	UFUNCTION(BlueprintCallable, Category = "Sabotage")
	void ForceNextAct();

	/** The player reached the site in time. Called by the site. */
	void InterruptAct(ASabotageSite* Site, AActor* Witness);

	// ---- What the player learns ----

	/** A trait of the culprit is now known. False if it is not the culprit's or already known. */
	UFUNCTION(BlueprintCallable, Category = "Sabotage")
	bool RevealTrait(FGameplayTag Trait, ESabotageFactSource Source, int32 ActIndex = -1);

	/** Reveals one trait not known yet (a document, a confession). False if all are known. */
	UFUNCTION(BlueprintCallable, Category = "Sabotage")
	bool RevealHint(ESabotageFactSource Source = ESabotageFactSource::Document);

	/** A clue at a site was examined. */
	UFUNCTION(BlueprintCallable, Category = "Sabotage")
	void ExamineClue(FName ClueId, AActor* Examiner);

	/** SuspectId was seen elsewhere during the act being prepared now. Ignored (false) if no act is
	 *  being prepared or if SuspectId is the culprit (it is away: it cannot be seen). */
	UFUNCTION(BlueprintCallable, Category = "Sabotage")
	bool RecordAlibi(FName SuspectId);

	/**
	 * SpeakerId tells what it knows about the culprit. The culprit always lies (it frames another
	 * suspect); others lie when bWantsToLie. Returns false if no case runs.
	 */
	UFUNCTION(BlueprintCallable, Category = "Sabotage")
	bool RequestTestimony(FName SpeakerId, bool bWantsToLie, FSabotageTestimony& OutTestimony);

	/** Adds a note on the board. */
	UFUNCTION(BlueprintCallable, Category = "Sabotage")
	void AddNote(FName SuspectId, FText Text);

	/** Puts a suspect on the board (first met). */
	UFUNCTION(BlueprintCallable, Category = "Sabotage")
	void RevealSuspect(FName SuspectId);

	// ---- Accusing ----

	/** True if SuspectId is the culprit: the case is solved. False: wrong (next act comes sooner). */
	UFUNCTION(BlueprintCallable, Category = "Sabotage")
	bool Accuse(FName SuspectId, AActor* Accuser);

	// ---- Reading the board ----

	UFUNCTION(BlueprintPure, Category = "Sabotage|Board")
	TArray<FName> GetKnownSuspects() const { return Data.KnownSuspects; }

	UFUNCTION(BlueprintPure, Category = "Sabotage|Board")
	ESabotageSuspectStatus GetSuspectStatus(FName SuspectId) const;

	/** Suspects still possible (known or not). */
	UFUNCTION(BlueprintPure, Category = "Sabotage|Board")
	int32 CountRemainingSuspects() const;

	UFUNCTION(BlueprintPure, Category = "Sabotage|Board")
	TArray<FSabotageFact> GetFacts() const { return Data.Facts; }

	UFUNCTION(BlueprintPure, Category = "Sabotage|Board")
	TArray<FSabotageAlibi> GetAlibis() const { return Data.Alibis; }

	UFUNCTION(BlueprintPure, Category = "Sabotage|Board")
	TArray<FSabotageTestimony> GetTestimonies() const { return Data.Testimonies; }

	UFUNCTION(BlueprintPure, Category = "Sabotage|Board")
	TArray<FSabotageNote> GetNotes() const { return Data.Notes; }

	UFUNCTION(BlueprintPure, Category = "Sabotage|Board")
	FText GetSuspectDisplayName(FName SuspectId) const;

	/** The whole board as text (debug, a simple screen). */
	UFUNCTION(BlueprintPure, Category = "Sabotage|Board")
	FText BuildBoardText() const;

	/** Something on the board changed (or a case started / ended). */
	UPROPERTY(BlueprintAssignable, Category = "Sabotage")
	FOnSabotageCaseChanged OnCaseChanged;

	// ---- Sites ----

	void RegisterSite(ASabotageSite* Site);
	void UnregisterSite(ASabotageSite* Site);

	/** Clues waiting at this site (not examined yet). */
	TArray<FSabotagePlacedClue> GetPendingCluesAt(FName SiteId) const;

	const FSabotagePlacedClue* FindClue(FName ClueId) const;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	FSabotageSaveData Data;

	UPROPERTY(Transient)
	TObjectPtr<USabotageCase> CachedCase;

	TMap<FName, TWeakObjectPtr<ASabotageSite>> Sites;

	int32 NextActHandle = 0;
	int32 CommitHandle = 0;
	FDelegateHandle KnowledgeHandle;
	FGameplayTag KnowledgeTag;

	const FSabotageSuspect* FindSuspect(FName SuspectId) const;
	bool IsTraitKnown(const FGameplayTag& Trait) const;
	bool IsRuledOut(const FSabotageSuspect& Suspect) const;
	FGameplayTag PickTraitToReveal(bool bAvoidPendingClues) const;

	void CancelSchedules();
	void ScheduleNextAct();
	void ScheduleCommit();
	void BeginAct();
	void CommitAct();
	ASabotageSite* ChooseSite(const FSabotageActSpec& Spec, const FSabotageSuspect* Culprit) const;
	void SyncSites();
	void FinishCase(bool bSolved);

	void HandleKnowledge(const FEventContext& Context);
	UFUNCTION()
	void HandleClockRebased(double Delta);

	void Publish(const FGameplayTag& EventTag, AActor* Sender, const FGameplayTagContainer& Tags, float Magnitude, FName Name) const;
	void Debug(const FString& Message, const FColor& Color = FColor::Orange) const;
	double Now() const;
	void Changed();
};
