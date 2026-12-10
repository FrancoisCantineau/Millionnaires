/* 
 * Millionnaires Project, 2025
 * Created by: "0nnen"
 * Last Updated by: "0nnen"
 * Class: "DispatchMissionDefinition" - Header
 * Notes: DataAsset describing a mission archetype for Dispatch/FPS missions.
 */
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "DispatchMissionDefinition.generated.h"

class UTexture2D;
class UDispatchMissionEvent;

/**
 * Mission Definition: defines what a mission is, how it spawns, where it can spawn,
 * and how long it stays available before expiring.
 */
UCLASS(BlueprintType)
class DISPATCH_API UDispatchMissionDefinition : public UDataAsset
{
    GENERATED_BODY()

public:
#pragma region GENERAL

    /// <summary>Unique identifier for this mission definition.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|General")
    FName missionId = NAME_None;

    /// <summary>Title shown to the player.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|General")
    FText title;

    /// <summary>Short description.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|General", meta=(MultiLine=true))
    FText description;

    /// <summary>Optional icon used by world notifications and mission details.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|General")
    TObjectPtr<UTexture2D> icon = nullptr;

    /// <summary>Mission mode (Dispatch now, FPS later).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|General")
    EDispatchMissionMode missionMode = EDispatchMissionMode::Dispatch;

    /// <summary>Mission location dropdown (must match a Mission Site in the level).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|General")
    EDispatchMissionLocation missionLocation = EDispatchMissionLocation::Any;

#pragma endregion GENERAL

#pragma region SUCCESS_MODEL

    /// <summary>Defines how success chance is computed when selecting characters.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Success")
    FDispatchMissionSuccessModel successModel;

#pragma endregion SUCCESS_MODEL


#pragma region TIME_LIMIT

    /// <summary>Offer time limit (seconds): if the player doesn't accept in time, the offer expires.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|TimeLimit", meta=(ClampMin="1.0"))
    float offerTimeLimitMinSec = 45.f;

    /// <summary>Offer time limit max (seconds). If equal to min, the time limit is fixed.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|TimeLimit", meta=(ClampMin="1.0"))
    float offerTimeLimitMaxSec = 90.f;

#pragma endregion TIME_LIMIT

#pragma region DIFFICULTY_RANGES

    /// <summary>Monster encounter chance range (0..10).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Difficulty", meta=(ClampMin="0", ClampMax="10"))
    FIntPoint monsterChanceRange10 = FIntPoint(1, 6);

    /// <summary>Loot chance range (0..10).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Difficulty", meta=(ClampMin="0", ClampMax="10"))
    FIntPoint lootChanceRange10 = FIntPoint(2, 8);

    /// <summary>Complication chance range (0..10).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Difficulty", meta=(ClampMin="0", ClampMax="10"))
    FIntPoint complicationChanceRange10 = FIntPoint(0, 5);

#pragma endregion DIFFICULTY_RANGES

#pragma region STAGE_DURATIONS

    /// <summary>Travel duration range (seconds).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Durations", meta=(ClampMin="0.1"))
    FVector2D travelDurationRangeSec = FVector2D(6.f, 14.f);

    /// <summary>Work duration range (seconds).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Durations", meta=(ClampMin="0.1"))
    FVector2D workDurationRangeSec = FVector2D(4.f, 10.f);

    /// <summary>Return duration range (seconds).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Durations", meta=(ClampMin="0.1"))
    FVector2D returnDurationRangeSec = FVector2D(6.f, 14.f);

#pragma endregion STAGE_DURATIONS

#pragma region TARGET

    /// <summary>Kind of mission (Dispatch.Mission.Scavenge, .Repair, .Rescue, .Explore...). For the UI and conditions.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Target", meta=(Categories="Dispatch.Mission"))
    FGameplayTag missionType;

    /// <summary>
    /// Zone the mission goes to. With a Haul Resource: the search is limited to this zone and its children
    /// (empty = the whole ship). Without: the exact place.
    /// </summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Target", meta=(Categories="Zone"))
    FGameplayTag targetZone;

    /// <summary>Resource the team brings back (Resource.Food). The zone picked is a logical place that still has some.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Target", meta=(Categories="Resource"))
    FGameplayTag haulResource;

    /// <summary>How the zone is picked among those that still have the resource.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Target")
    EDispatchZonePreference zonePreference = EDispatchZonePreference::Balanced;

    /// <summary>Zones with less of the resource than this are not worth the trip.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Target", meta=(ClampMin="0.0"))
    float minResourceInZone = 2.f;

    /// <summary>Zones need all these traits (Zone.Trait.Industrial...).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Target")
    FGameplayTagContainer requiredZoneTraits;

    /// <summary>Danger used when no zone data exists (0..1).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Target", meta=(ClampMin="0.0", ClampMax="1.0"))
    float baseDanger01 = 0.2f;

    /// <summary>Travel and return durations come from the zone's distance instead of the ranges above.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Target")
    bool bScaleTravelWithZoneDistance = true;

    /// <summary>Multiplies how much the team can carry back (heavy parts: lower).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Target", meta=(ClampMin="0.0"))
    float haulMultiplier = 1.f;

#pragma endregion TARGET

#pragma region REWARDS

    /// <summary>Extra rewards on success (and partially on partial success).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Rewards")
    TArray<FDispatchRewardEntry> rewards;

    /// <summary>Units of a random other resource found on a lucky roll (loot chance bar).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Rewards", meta=(ClampMin="0.0"))
    float bonusFindAmount = 2.f;

    /// <summary>Experience per agent on success (failure gives 40 %), spread over the weighted skills.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Rewards", meta=(ClampMin="0.0"))
    float experience = 1.f;

#pragma endregion REWARDS

#pragma region EVENTS

    /// <summary>What can happen out there. Each is rolled once per eligible stage.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category="Dispatch|Missions|Events")
    TArray<TObjectPtr<UDispatchMissionEvent>> events;

    /// <summary>Stress every agent takes just by going (0..1).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Events", meta=(ClampMin="0.0", ClampMax="1.0"))
    float stressPerMission01 = 0.05f;

    /// <summary>Fatigue every agent takes (0..1).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Events", meta=(ClampMin="0.0", ClampMax="1.0"))
    float fatiguePerMission01 = 0.2f;

#pragma endregion EVENTS

#pragma region OFFERING

    /// <summary>Relative chance to be offered (needs of the ship raise it).</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Offering", meta=(ClampMin="0.0"))
    float offerWeight = 1.f;

    /// <summary>Not offered before this day.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Offering", meta=(ClampMin="1"))
    int32 minDay = 1;

    /// <summary>Offers + running missions of this definition at the same time.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Offering", meta=(ClampMin="1"))
    int32 maxConcurrent = 1;

    /// <summary>Can be offered again after it was done once.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Offering")
    bool bRepeatable = true;

    /// <summary>The player can ask for it ("we need food") instead of waiting for the ship to offer it.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Offering")
    bool bRequestable = true;

    /// <summary>Only offered by scripts / requests, never by the automatic spawner.</summary>
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dispatch|Missions|Offering")
    bool bScriptOnly = false;

#pragma endregion OFFERING

#if WITH_EDITOR
    virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
