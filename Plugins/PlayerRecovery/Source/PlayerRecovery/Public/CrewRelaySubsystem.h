#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewRelaySubsystem.generated.h"

class APawn;
class APlayerController;
class ARecoveryPoint;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCrewRelay, FName, DownCrewId, FName, NewCrewId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCrewBodyRecovered, FName, CrewId, ARecoveryPoint*, Point);

/**
 * Crew relay: in an important mission, when the controlled crew member goes down, the player takes
 * over the next one (from the roster provider, Dispatch, or the fallback roster) who starts at an
 * ACrewRelayStart. The body stays where it fell: loot it, carry it to an infirmary bed
 * (ARecoveryPoint) and the crew member is saved. The ship clock never stops meanwhile.
 *
 * Events on the bus: Event.Crew.MemberDown (Name = CrewId, Sender = body), Event.Crew.Relay
 * (Name = new CrewId, Sender = new pawn), Event.Crew.MemberRecovered (Name = CrewId, Sender = body).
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
	 * next crew member, possess it) and returns true; the body stays. False = caller falls back to
	 * the infirmary wake-up.
	 */
	UFUNCTION(BlueprintCallable, Category = "Crew Relay")
	bool HandlePlayerDown(APawn* DownPawn);

	/** Saves a downed crew member whose body reached Point (called by UBodyCarrierComponent). */
	UFUNCTION(BlueprintCallable, Category = "Crew Relay")
	bool RecoverBody(AActor* Body, ARecoveryPoint* Point);

	UFUNCTION(BlueprintPure, Category = "Crew Relay")
	bool IsRelayInProgress() const { return bRelayInProgress; }

	/** Bodies of downed crew members still in the level. */
	UFUNCTION(BlueprintPure, Category = "Crew Relay")
	TArray<AActor*> GetDownedBodies() const;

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
	void FinishRelay();
	void Publish(const FGameplayTag& Tag, AActor* Sender, FName Name) const;
	void SetInputBlocked(APlayerController* PC, bool bBlocked) const;

	UPROPERTY()
	TObjectPtr<UObject> RosterProvider;

	TSet<FName> AllowReasons;
	TSet<FName> DownCrewIds;
	TArray<TWeakObjectPtr<AActor>> DownedBodies;
	TArray<TPair<FGameplayTag, FDelegateHandle>> EventSubscriptions;

	// Relay in progress.
	bool bRelayInProgress = false;
	TWeakObjectPtr<APlayerController> RelayController;
	FName RelayCrewId;
	FName RelayDownCrewId;
	FText RelayDisplayName;

	UPROPERTY(Transient)
	TSubclassOf<APawn> RelayPawnClass;
	FTimerHandle RelayTimer;
};
