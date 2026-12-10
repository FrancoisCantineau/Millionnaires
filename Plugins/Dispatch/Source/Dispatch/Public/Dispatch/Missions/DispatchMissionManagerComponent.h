/* 
 * Millionnaires Project, 2025
 * Created by: "0nnen"
 * Last Updated by: "0nnen"
 * Class: "DispatchMissionManagerComponent" - Header
 * Notes: Control room view of the Dispatch: forwards to UDispatchSubsystem and drives the map sites.
 */
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "DispatchMissionManagerComponent.generated.h"

class UDispatchMissionDefinition;
class ADispatchMissionSiteActor;
class UDispatchSubsystem;

#pragma region DELEGATES

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDispatchOfferAdded, const FGuid&, OfferId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDispatchOfferRemoved, const FGuid&, OfferId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDispatchOfferExpired, const FGuid&, OfferId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDispatchOfferAccepted, const FGuid&, OfferId);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDispatchMissionStateChanged, const FGuid&, MissionId, EDispatchMissionState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDispatchMissionProgress, const FGuid&, MissionId, float, Progress01);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDispatchMissionTimePausedChanged, bool, bIsPaused);

#pragma endregion DELEGATES

/**
 * The control room's handle on the Dispatch. The simulation itself lives in UDispatchSubsystem
 * (it keeps running when the player is not at the desk and is saved); this component:
 *  - hands its mission list and spawn settings to the subsystem (bConfigureDispatch),
 *  - lights the map sites (Mission Site actors) for offers and running missions,
 *  - keeps the Blueprint API and events of the original component (pawns in, pawns out).
 * Attach to your Dispatch PlayerController (or a central Dispatch manager actor).
 */
UCLASS(ClassGroup=(Dispatch), meta=(BlueprintSpawnableComponent))
class DISPATCH_API UDispatchMissionManagerComponent : public UActorComponent
{
    GENERATED_BODY()

public:
#pragma region LIFECYCLE

    /// <summary>Constructor.</summary>
    UDispatchMissionManagerComponent();

    /// <summary>Called when the game starts.</summary>
    virtual void BeginPlay() override;

    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    /// <summary>The Dispatch this component shows.</summary>
    UFUNCTION(BlueprintPure, Category="Dispatch|Missions")
    UDispatchSubsystem* GetDispatch() const;

#pragma endregion LIFECYCLE

#pragma region API_RUN

    /// <summary>Resets day counter, clears offers/missions, and restarts spawning.</summary>
    UFUNCTION(BlueprintCallable, Category="Dispatch|Missions|Run")
    void StartNewRun();

    /// <summary>Skips dispatch time to the start of the next day (upkeep, healing and missions advance).</summary>
    UFUNCTION(BlueprintCallable, Category="Dispatch|Missions|Run")
    void AdvanceDay();

    /// <summary>Returns current day.</summary>
    UFUNCTION(BlueprintPure, Category="Dispatch|Missions|Run")
    int32 GetCurrentDay() const;

#pragma endregion API_RUN

#pragma region API_TIME

    /**
     * Pauses/unpauses mission time.
     * While paused:
     * - offer timers don't tick (no expiry)
     * - no new offers spawn
     * - active mission simulation doesn't progress
     */
    UFUNCTION(BlueprintCallable, Category="Dispatch|Missions|Time")
    void SetMissionTimePaused(bool bPaused);

    /// <summary>Returns whether mission time is paused.</summary>
    UFUNCTION(BlueprintPure, Category="Dispatch|Missions|Time")
    bool IsMissionTimePaused() const;

#pragma endregion API_TIME

#pragma region API_OFFERS

    /// <summary>Returns a copy of current offers.</summary>
    UFUNCTION(BlueprintPure, Category="Dispatch|Missions|Offers")
    TArray<FDispatchMissionOffer> GetOffers() const;

    /// <summary>Finds an offer by id.</summary>
    UFUNCTION(BlueprintCallable, Category="Dispatch|Missions|Offers")
    bool TryGetOffer(const FGuid& OfferId, FDispatchMissionOffer& OutOffer) const;

    /**
     * Accepts an offer with the selected agents.
     * - Dispatch missions: 1..N agents
     * - FPS missions: exactly 1 agent (future)
     */
    UFUNCTION(BlueprintCallable, Category="Dispatch|Missions|Offers")
    bool AcceptOffer(const FGuid& OfferId, const TArray<APawn*>& SelectedAgents);

    /// <summary>Declines an offer (removes it).</summary>
    UFUNCTION(BlueprintCallable, Category="Dispatch|Missions|Offers")
    bool DeclineOffer(const FGuid& OfferId);

#pragma endregion API_OFFERS

#pragma region API_SUCCESS

    /// <summary>Returns whether a pawn is already assigned to any active mission.</summary>
    UFUNCTION(BlueprintPure, Category="Dispatch|Missions|Agents")
    bool IsAgentBusy(APawn* Agent) const;

    /// <summary>Computes success chance for an offer given selected agents (0..1) and outputs a breakdown.</summary>
    UFUNCTION(BlueprintCallable, Category="Dispatch|Missions|Success")
    bool ComputeOfferSuccessChance(const FGuid& OfferId, const TArray<APawn*>& SelectedAgents, float& OutChance01, FDispatchMissionSuccessBreakdown& OutBreakdown) const;

    /// <summary>Legacy entry of the success formula (pawns in). Uses the Dispatch subsystem of the pawns' world; no zone target.</summary>
    static float ComputeSuccessChance(const UDispatchMissionDefinition* Definition, const FDispatchMissionDifficulty& Difficulty, EDispatchMissionLocation Location, const TArray<APawn*>& Agents, FDispatchMissionSuccessBreakdown& OutBreakdown);

    /// <summary>Crew ids of pawns with a Dispatch Agent component (others skipped).</summary>
    static TArray<FName> PawnsToAgentIds(const TArray<APawn*>& Agents);

#pragma endregion API_SUCCESS

 #pragma region API_MISSIONS

    /// <summary>Returns a copy of all active missions.</summary>
    UFUNCTION(BlueprintPure, Category="Dispatch|Missions")
    TArray<FDispatchActiveMission> GetActiveMissions() const;

    /// <summary>Finds an active mission by id.</summary>
    UFUNCTION(BlueprintCallable, Category="Dispatch|Missions")
    bool TryGetActiveMission(const FGuid& MissionId, FDispatchActiveMission& OutMission) const;

    /// <summary>Finds an active mission by source offer id (useful right after accept).</summary>
    UFUNCTION(BlueprintCallable, Category="Dispatch|Missions")
    bool TryGetActiveMissionFromOffer(const FGuid& SourceOfferId, FDispatchActiveMission& OutMission) const;

#pragma endregion API_MISSIONS

#pragma region EVENTS

    UPROPERTY(BlueprintAssignable, Category="Dispatch|Missions|Events")
    FDispatchOfferAdded OnOfferAdded;

    UPROPERTY(BlueprintAssignable, Category="Dispatch|Missions|Events")
    FDispatchOfferRemoved OnOfferRemoved;

    UPROPERTY(BlueprintAssignable, Category="Dispatch|Missions|Events")
    FDispatchOfferExpired OnOfferExpired;

    UPROPERTY(BlueprintAssignable, Category="Dispatch|Missions|Events")
    FDispatchOfferAccepted OnOfferAccepted;

    UPROPERTY(BlueprintAssignable, Category="Dispatch|Missions|Events")
    FDispatchMissionStateChanged OnMissionStateChanged;

    UPROPERTY(BlueprintAssignable, Category="Dispatch|Missions|Events")
    FDispatchMissionProgress OnMissionProgress;

    /// <summary>Fired when time pause changes.</summary>
    UPROPERTY(BlueprintAssignable, Category="Dispatch|Missions|Events")
    FDispatchMissionTimePausedChanged OnMissionTimePausedChanged;

#pragma endregion EVENTS

#pragma region SETTINGS

    /// <summary>Missions this control room can offer (added to the Dispatch's list).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Definitions")
    TArray<TObjectPtr<UDispatchMissionDefinition>> availableDefinitions;

    /// <summary>If true, offers are spawned automatically over time.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Offers")
    bool bAutoSpawnOffers = true;

    /// <summary>Range of seconds between offer spawns.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Offers")
    FVector2D offerIntervalRangeSec = FVector2D(12.f, 25.f);

    /// <summary>Kept for old assets; offer time limits now come from each mission definition.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Offers")
    FVector2D defaultOfferTimeLimitRangeSec = FVector2D(45.f, 90.f);

    /// <summary>If true, offers are shown on Mission Site actors placed in the level (zone tag, then Mission Location).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Locations")
    bool bUseMissionSites = true;

    /// <summary>Legacy: on BeginPlay, push the definitions and spawn settings above into the Dispatch, only when Project Settings > Dispatch lists no mission.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions")
    bool bConfigureDispatch = true;

#pragma endregion SETTINGS

protected:
#pragma region INTERNAL

    UFUNCTION()
    void HandleOfferAdded(const FGuid& OfferId);

    UFUNCTION()
    void HandleOfferRemoved(const FGuid& OfferId);

    UFUNCTION()
    void HandleOfferExpired(const FGuid& OfferId);

    UFUNCTION()
    void HandleOfferAccepted(const FGuid& OfferId, const FGuid& MissionId);

    UFUNCTION()
    void HandleMissionStateChanged(const FGuid& MissionId, EDispatchMissionState NewState);

    UFUNCTION()
    void HandleMissionProgress(const FGuid& MissionId, float Progress01);

    UFUNCTION()
    void HandlePausedChanged(bool bPaused);

    UFUNCTION()
    void HandleRestored();

    /// <summary>Picks a free site for an offer: zone tag first (most specific), then Mission Location, then Any.</summary>
    ADispatchMissionSiteActor* PickMissionSite(const FDispatchMissionOffer& Offer) const;

    /// <summary>Fallback world position when no sites are available.</summary>
    FVector GetFallbackWorldLocation(const FGuid& Seed) const;

#pragma endregion INTERNAL

private:
    TWeakObjectPtr<UDispatchSubsystem> dispatch;

    /// <summary>Site lit for each offer / mission.</summary>
    TMap<FGuid, TWeakObjectPtr<ADispatchMissionSiteActor>> siteByOffer;
    TMap<FGuid, TWeakObjectPtr<ADispatchMissionSiteActor>> siteByMission;
};
