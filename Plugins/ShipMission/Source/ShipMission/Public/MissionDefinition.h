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
 * triggers/resolves power incidents; a HUD can show the subtitle).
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

	/** Voice lines, escalation steps, power cuts, power restores... Each cue fires once per run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Cues")
	TArray<FMissionCue> Cues;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("MissionDefinition"), GetFName());
	}
};
