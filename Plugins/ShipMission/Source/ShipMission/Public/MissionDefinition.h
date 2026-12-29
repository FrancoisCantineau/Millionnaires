#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "MissionDefinition.generated.h"

class USoundBase;

/** When a mission cue fires. */
UENUM(BlueprintType)
enum class EMissionCueTrigger : uint8
{
	/** When the mission appears (the problem shows up on the dashboard). */
	OnMissionStarted,
	/** When the player leaves the start area (the control room). */
	OnLeftStartArea,
	/** When ElapsedSeconds have passed since the mission started. The ship clock never stops,
	 *  even in the control room: use these as escalation steps (power cut on the route, creature
	 *  more active, crew member in danger...). */
	AtElapsed,
	/** When the player first enters the area AreaTag (an AMissionAreaVolume) during the mission. */
	OnEnterArea,
	/** When the objective ObjectiveTag is completed. */
	OnObjectiveCompleted,
	/** When every objective is done (the player must now go back). */
	OnReturning,
	/** Back in the control room with the objectives done. */
	OnSucceeded,
	/** The game declared the mission failed (FailMission). */
	OnFailed
};

/**
 * Something that happens during a mission: a crew member speaking over the PA, a power cut,
 * power coming back... The mission plugin only fires it (delegate + event bus); what it does in the
 * world is done by whoever listens (MissionShipWorldBridge plays the voice on the ship speakers and
 * triggers/resolves power incidents, MissionDialogueBridge says the subtitle on the radio).
 */
USTRUCT(BlueprintType)
struct SHIPMISSION_API FMissionCue
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue")
	EMissionCueTrigger Trigger = EMissionCueTrigger::OnMissionStarted;

	/** Seconds since the mission started (AtElapsed only). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue", meta = (EditCondition = "Trigger == EMissionCueTrigger::AtElapsed", ClampMin = "0"))
	float ElapsedSeconds = 120.f;

	/** This cue makes things worse: the mission pressure level goes up by one
	 *  (Event.Mission.PressureRaised). The creature AI, lights, music can read GetPressureLevel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue")
	bool bRaisesPressure = false;

	/** Area to enter (OnEnterArea only). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue", meta = (EditCondition = "Trigger == EMissionCueTrigger::OnEnterArea"))
	FGameplayTag AreaTag;

	/** Objective to complete (OnObjectiveCompleted only). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue", meta = (EditCondition = "Trigger == EMissionCueTrigger::OnObjectiveCompleted"))
	FGameplayTag ObjectiveTag;

	/** Optional free tag, published with Event.Mission.Cue (for Blueprints or the orchestrator to react). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue")
	FGameplayTag CueTag;

	/** Voice line or sound played on the ship speakers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue|Voice")
	TObjectPtr<USoundBase> Voice = nullptr;

	/** Subtitle for the voice line (shown by the HUD if it listens to OnMissionCue). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue|Voice", meta = (MultiLine = true))
	FText Subtitle;

	/** Who talks ("Meridian", "Mara"...): an id the radio bridge knows. None = ship announcement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue|Voice")
	FName SpeakerId;

	/** Speakers of this zone play the voice (Zone.Command...). Empty = every speaker of the ship. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue|Voice")
	FGameplayTag SpeakerZone;

	/** Cut the power in this zone (lights to emergency, speakers and metro off). Empty = nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue|Power")
	FGameplayTag PowerCutZone;

	/** Bring the power back in this zone. Empty = nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue|Power")
	FGameplayTag PowerRestoreZone;
};

/**
 * An objective completed by events on the gameplay event bus, with no component to place: "repair
 * the relay" = Event.Repair.Done with Objective.SubstationB.Relay in its tags, "find 3 fuses" =
 * Event.Item.PickedUp with Item.Fuse, Count 3. Whoever publishes the event never knows a mission exists.
 */
USTRUCT(BlueprintType)
struct SHIPMISSION_API FMissionEventObjective
{
	GENERATED_BODY()

	/** Id of the objective (completes it like UMissionObjectiveComponent would). Required. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FGameplayTag ObjectiveTag;

	/** Event that counts (child tags count too: Event.Repair also hears Event.Repair.Done). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FGameplayTag EventTag;

	/** The event must carry all of these in its AdditionalTags (item, zone, target...). Empty = any. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FGameplayTagContainer RequiredEventTags;

	/** How many such events complete it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective", meta = (ClampMin = "1"))
	int32 Count = 1;

	/** Dashboard / HUD text ("Rearmer le relais de la sous-station B"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FText Description;
};

/** Readable name of an objective of ObjectiveTags (event objectives have their own Description). */
USTRUCT(BlueprintType)
struct SHIPMISSION_API FMissionObjectiveText
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FGameplayTag ObjectiveTag;

	/** "Repair the substation B relay". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FText Description;
};

/** One step of a mission done in order: everything in it can be done now, in any order. */
USTRUCT(BlueprintType)
struct SHIPMISSION_API FMissionStep
{
	GENERATED_BODY()

	/** Objectives of the mission that open together. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Step")
	FGameplayTagContainer Objectives;
};

/** What succeeding gives. The mission only publishes it (Event.Mission.Reward); bridges and the game grant it. */
USTRUCT(BlueprintType)
struct SHIPMISSION_API FMissionReward
{
	GENERATED_BODY()

	/** Money, sent as the event's Magnitude (the economy listens). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward", meta = (ClampMin = "0"))
	int32 Money = 0;

	/** Free reward tags (Reward.Shortcut.Atrium, Reward.Crew.Mechanic...), sent in AdditionalTags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward")
	FGameplayTagContainer RewardTags;

	/** Shortcuts opened on success (published as Event.Shortcut.UnlockRequested, one per tag). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward")
	FGameplayTagContainer UnlockShortcuts;
};

/**
 * One FPS mission: a problem appears on the dashboard, the player leaves the control room, completes
 * the objectives (a repair...) and comes back. There is no countdown: the ship clock runs from the
 * moment the problem appears, and the AtElapsed cues make things worse the longer the player waits. Create one per mission (right click > Miscellaneous > Data Asset > MissionDefinition).
 */
UCLASS(BlueprintType)
class SHIPMISSION_API UMissionDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Unique id of the mission (Mission.SubstationB...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	FGameplayTag MissionTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	FText Title;

	/** Shown on the control room dashboard. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission", meta = (MultiLine = true))
	FText Briefing;

	/** Area the player starts in (OnLeftStartArea cues). Usually Area.ControlRoom. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Areas")
	FGameplayTag StartAreaTag;

	/** Area to come back to once the objectives are done. Usually Area.ControlRoom. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Areas")
	FGameplayTag ReturnAreaTag;

	/** Every objective must be completed (UMissionObjectiveComponent with the same tag). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Objectives")
	FGameplayTagContainer ObjectiveTags;

	/** More objectives, completed by events on the event bus (no component needed). Also required. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Objectives", meta = (TitleProperty = "ObjectiveTag"))
	TArray<FMissionEventObjective> EventObjectives;

	/** What the dashboard and the map call the objectives of Objective Tags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Objectives", meta = (TitleProperty = "ObjectiveTag"))
	TArray<FMissionObjectiveText> ObjectiveTexts;

	/** Order of the objectives: those of a step wait until every step before it is done (cut the gas,
	 *  then change the valve). Objectives listed in no step can be done at any time. Empty = no order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Objectives")
	TArray<FMissionStep> Steps;

	/** True if the steps before this objective are done (Done = the completed objectives). */
	bool IsObjectiveOpen(const FGameplayTag& ObjectiveTag, const FGameplayTagContainer& Done) const;

	/** Text of an objective; without one, the end of its tag (Objective.SubstationB.Relay -> Relay). */
	UFUNCTION(BlueprintPure, Category = "Mission")
	FText GetObjectiveText(FGameplayTag ObjectiveTag) const;

	/** Published on success (Event.Mission.Reward). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Reward")
	FMissionReward Reward;

	/** Ship problem this mission fixes (Incident.Power...). Glue plugins use it: MissionShipWorldBridge
	 *  offers the mission when such an incident starts and resolves the incident on success. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Link")
	FGameplayTag LinkedIncidentTag;

	/** Zone of that problem (hierarchical). Empty = any zone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Link")
	FGameplayTag LinkedZone;

	/** The problem only counts once it hits this system (Incident.AffectsSystem.Power...): a short circuit
	 *  that leaves the current on does not bring a blackout mission yet. Empty = any problem of the kind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Link")
	FGameplayTag LinkedSystem;

	/** The problem was fixed another way (a Dispatch team, a power panel) while this mission runs:
	 *  still in the start area = the mission is dropped; already out = its objectives count as done,
	 *  come back. Off = the mission goes on without its problem. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Link")
	bool bEndsWithIncident = true;

	/** The linked problem ends as soon as every objective is done, before the way back. Needed when the
	 *  repaired things do not end it themselves (a mission of several repairs). Off = on success. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Link")
	bool bObjectivesEndIncident = false;

	/** Every objective tag: ObjectiveTags plus the event objectives. */
	FGameplayTagContainer GetRequiredObjectives() const
	{
		FGameplayTagContainer All = ObjectiveTags;
		for (const FMissionEventObjective& Objective : EventObjectives)
		{
			if (Objective.ObjectiveTag.IsValid())
			{
				All.AddTag(Objective.ObjectiveTag);
			}
		}
		return All;
	}

	/** Voice lines, escalation steps, power cuts, power restores... Each cue fires once per run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Cues")
	TArray<FMissionCue> Cues;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("MissionDefinition"), GetFName());
	}
};
