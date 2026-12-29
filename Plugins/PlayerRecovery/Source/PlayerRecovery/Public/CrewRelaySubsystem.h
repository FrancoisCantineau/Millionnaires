#pragma once

#include "CoreMinimal.h"
#include "CrewRelaySaveTypes.h"
#include "CrewRosterProvider.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewRelaySubsystem.generated.h"

class APawn;
class APlayerController;
class ARecoveryPoint;
class UCrewMemberComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCrewRelay, FName, DownCrewId, FName, NewCrewId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnCrewRelayStarted, FName, DownCrewId, const FText&, DownName, FName, NextCrewId, const FText&, NextName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCrewNobodyLeft, FName, DownCrewId, const FText&, DownName);
/** Shows the choice of who takes over. True = shown, and ChooseRelay will be called (or time runs out). */
DECLARE_DELEGATE_RetVal_TwoParams(bool, FShowRelayChoice, const TArray<FCrewRelayCandidate>& /*Candidates*/, float /*Seconds*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnCrewBodyAdded, AActor* /*Body*/, bool /*bRestored*/);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCrewBodyRecovered, FName, CrewId, const FText&, DisplayName, ARecoveryPoint*, Point);

/**
 * Crew relay: in an important mission, when the controlled crew member goes down, the player takes
 * over the next one (from the roster provider, Dispatch, or the fallback roster) who starts at an
 * ACrewRelayStart. The body stays where it fell: loot it, carry it to an infirmary bed
 * (ARecoveryPoint) and the crew member is saved. The ship clock never stops meanwhile.
 *
 * Events on the bus: Event.Crew.MemberDown (Name = CrewId, Sender = body), Event.Crew.Relay
 * (Name = new CrewId, Sender = new pawn), Event.Crew.MemberRecovered (Name = CrewId, Sender = body),
 * Event.Crew.BodyRestored (a body put back by a loaded save: Name = CrewId, Sender = body).
 */
UCLASS()
class PLAYERRECOVERY_API UCrewRelaySubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UCrewRelaySubsystem* Get(const UObject* WorldContext);

	/** Object implementing ICrewRosterProvider (null = fallback roster of the settings). */
	UFUNCTION(BlueprintCallable, Category = "Crew Relay")
	void SetRosterProvider(UObject* Provider);

	/** Allows or forbids the relay for a reason (missions do it through RelayStartEvents/RelayEndEvents). */
	UFUNCTION(BlueprintCallable, Category = "Crew Relay")
	void SetRelayAllowed(FName Reason, bool bAllowed);

	/** Enabled, allowed now, and someone is left to take over DownPawn. */
	UFUNCTION(BlueprintPure, Category = "Crew Relay")
	bool CanRelay(APawn* DownPawn) const;

	/**
	 * DownPawn (controlled by the player) went down. If a relay is possible it starts (fade, spawn the
	 * next crew member, possess it) and returns true; the body stays. Also true when there is nothing
	 * to do (already down, relay running). False = caller falls back to the infirmary wake-up.
	 */
	UFUNCTION(BlueprintCallable, Category = "Crew Relay")
	bool HandlePlayerDown(APawn* DownPawn);

	/** Saves a downed crew member whose body reached Point (called by UBodyCarrierComponent). */
	UFUNCTION(BlueprintCallable, Category = "Crew Relay")
	bool RecoverBody(AActor* Body, ARecoveryPoint* Point);

	UFUNCTION(BlueprintPure, Category = "Crew Relay")
	bool IsRelayInProgress() const { return bRelayInProgress; }

	/**
	 * Set by a screen that lets the player choose who takes over (the CrewRelayChoice plugin). Asked once the
	 * screen is black, when at least two members can go. The ship clock goes on meanwhile.
	 */
	FShowRelayChoice ShowChoice;

	/** The player's choice. Ignored when no choice is being made. */
	UFUNCTION(BlueprintCallable, Category = "Crew Relay")
	void ChooseRelay(FName CrewId);

	UFUNCTION(BlueprintPure, Category = "Crew Relay")
	bool IsChoosingRelay() const { return bChoosing; }

	/** Bodies of downed crew members still in the level. */
	UFUNCTION(BlueprintPure, Category = "Crew Relay")
	TArray<AActor*> GetDownedBodies() const;

	/** Crew id of the pawn the player controls (the starting id of the settings if it has none). */
	UFUNCTION(BlueprintPure, Category = "Crew Relay")
	FName GetControlledCrewId() const;

	/** Health a crew member takes over with, 0..1 (1 when the roster does not say). */
	UFUNCTION(BlueprintPure, Category = "Crew Relay")
	float GetMemberHealth01(FName CrewId) const;

	/** Crew Member component of Pawn, added and named after the controlled member if missing. */
	UCrewMemberComponent* EnsureCrewMember(APawn* Pawn);

	/**
	 * The body of CrewId was dealt with elsewhere (a search party found the crew member): it leaves
	 * the level, but never in front of the player nor from their shoulder; it waits until then.
	 */
	UFUNCTION(BlueprintCallable, Category = "Crew Relay")
	void ForgetBody(FName CrewId);

	/** Bodies and controlled member, for a save (bodies of the other levels included). */
	FCrewRelaySaveData GetSaveData() const;

	/** Puts the bodies of this level back (spawned if missing) and removes those the save does not have. */
	void RestoreSaveData(const FCrewRelaySaveData& Data);

	/** Someone went down and the next one takes over: the screen fades to black (after the choice, if there is one). */
	UPROPERTY(BlueprintAssignable, Category = "Crew Relay")
	FOnCrewRelayStarted OnRelayStarted;

	/** The relay was allowed but there is no one left: the player wakes up at the infirmary. */
	UPROPERTY(BlueprintAssignable, Category = "Crew Relay")
	FOnCrewNobodyLeft OnNobodyLeft;

	/** A body lies in the level (just fell, or restored from a save). */
	FOnCrewBodyAdded OnBodyAdded;

	/** The player controls the next crew member. */
	UPROPERTY(BlueprintAssignable, Category = "Crew Relay")
	FOnCrewRelay OnCrewRelay;

	UPROPERTY(BlueprintAssignable, Category = "Crew Relay")
	FOnCrewBodyRecovered OnBodyRecovered;

protected:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	bool PickNextMember(FName ExcludedCrewId, FName& OutCrewId, TSubclassOf<APawn>& OutPawnClass, FText& OutDisplayName) const;
	bool IsRelayAllowed() const;
	/** The screen is black: asks who goes, or goes on with the one already picked. */
	void OfferChoice();
	/** Black screen with the name, then the new one. */
	void AnnounceRelay(float Seconds);
	void FinishRelay();
	/** Leaves only the body: no more needs, senses, prompts or screen effects on it. */
	void StopBody(AActor* Body) const;
	AActor* FindBody(FName CrewId) const;
	void RemoveBody(AActor* Body);
	AActor* SpawnBody(const FCrewBodySaveData& Data);
	void TryForgetBodies();
	FName GetLevelName() const;
	void Publish(const FGameplayTag& Tag, AActor* Sender, FName Name) const;
	void SetInputBlocked(APlayerController* PC, bool bBlocked) const;

	UPROPERTY()
	TObjectPtr<UObject> RosterProvider;

	TSet<FName> AllowReasons;
	TSet<FName> DownCrewIds;
	TArray<TWeakObjectPtr<AActor>> DownedBodies;
	/** Bodies lying in other levels, kept for the save. */
	TArray<FCrewBodySaveData> OtherLevelBodies;
	TSet<FName> BodiesToForget;
	FTimerHandle ForgetTimer;
	TArray<TPair<FGameplayTag, FDelegateHandle>> EventSubscriptions;

	// Relay in progress.
	bool bRelayInProgress = false;
	bool bChoosing = false;
	FText RelayDownName;
	TWeakObjectPtr<APlayerController> RelayController;
	FName RelayCrewId;
	FName RelayDownCrewId;
	FText RelayDisplayName;

	UPROPERTY(Transient)
	TSubclassOf<APawn> RelayPawnClass;
	FTimerHandle RelayTimer;
};
