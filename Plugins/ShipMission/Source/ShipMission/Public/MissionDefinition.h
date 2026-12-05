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
	/** When the timer starts (player leaves the start area). */
	OnTimerStarted,
	/** When the time left drops to TimeRemaining seconds. */
	AtTimeRemaining,
	/** When the player first enters the area AreaTag (an AMissionAreaVolume) during the mission. */
	OnEnterArea,
	/** When the objective ObjectiveTag is completed. */
	OnObjectiveCompleted,
	/** When every objective is done (the player must now go back). */
	OnReturning,
	/** Back in the control room in time. */
	OnSucceeded,
	/** Timer ran out. */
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
	EMissionCueTrigger Trigger = EMissionCueTrigger::OnTimerStarted;

	/** Seconds left on the timer (AtTimeRemaining only). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue", meta = (EditCondition = "Trigger == EMissionCueTrigger::AtTimeRemaining", ClampMin = "0"))
	float TimeRemaining = 60.f;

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
 * One FPS mission: leave the control room, complete the objectives (a repair...), come back before
 * the timer runs out. Create one per mission (right click > Miscellaneous > Data Asset > MissionDefinition).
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

	/** Seconds the player has, from leaving the start area to coming back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Timer", meta = (ClampMin = "1"))
	float TimeLimitSeconds = 480.f;

	/** Event.Mission.TimeWarning fires when this many seconds are left. 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Timer", meta = (ClampMin = "0"))
	float WarningTimeRemaining = 90.f;

	/** Area the player starts in; the timer starts when he leaves it. Usually Area.ControlRoom. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Areas")
	FGameplayTag StartAreaTag;

	/** Area to come back to once the objectives are done. Usually Area.ControlRoom. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Areas")
	FGameplayTag ReturnAreaTag;

	/** If true the timer starts as soon as the mission starts, without waiting to leave the start area. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Timer")
	bool bStartTimerImmediately = false;

	/** Every objective must be completed (UMissionObjectiveComponent with the same tag). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Objectives")
	FGameplayTagContainer ObjectiveTags;

	/** Voice lines, power cuts, power restores... during the mission. Each cue fires once per run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Cues")
	TArray<FMissionCue> Cues;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("MissionDefinition"), GetFName());
	}
};
