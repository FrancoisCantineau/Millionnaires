#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "IncidentDefinition.generated.h"

class USoundBase;
class UTexture2D;

/** How bad an incident is. Drives alarms, the dashboard order and the event bus (Magnitude). */
UENUM(BlueprintType)
enum class EShipIncidentSeverity : uint8
{
	/** A nuisance: one zone degraded, nothing urgent. */
	Minor,
	/** A real problem: the crew needs someone to go. Alarms start from here by default. */
	Major,
	/** The zone is being lost: crew in danger, damage spreading. */
	Critical
};

/**
 * One step of an incident getting worse with time (ship clock). Steps apply in order, each once.
 * Example, a coolant leak: after 120 s it becomes Major and locks the doors, after 300 s it becomes
 * Critical and spreads to the neighbouring zones.
 */
USTRUCT(BlueprintType)
struct SHIPWORLD_API FIncidentEscalationStage
{
	GENERATED_BODY()

	/** Game seconds since the incident started (ship clock, so it pauses with the game). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Escalation", meta = (ClampMin = "0"))
	float AfterSeconds = 120.f;

	/** Severity once this step applies (never lowers it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Escalation")
	EShipIncidentSeverity Severity = EShipIncidentSeverity::Major;

	/** More systems reached (Incident.AffectsSystem.Door: the doors lock now...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Escalation")
	FGameplayTagContainer AddSystems;

	/** The same incident starts in these zones too. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Escalation")
	FGameplayTagContainer SpreadToZones;

	/** The same incident starts in the neighbours of its zone (Project Settings > Game > Ship World > Zones). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Escalation")
	bool bSpreadToNeighbours = false;

	/** Played on the speakers of the incident's zone when the step applies (nothing if empty). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Escalation|Announcement")
	TObjectPtr<USoundBase> AnnouncementSound = nullptr;

	/** Subtitle of the announcement, published with Event.Incident.Escalated for the HUD. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Escalation|Announcement", meta = (MultiLine = true))
	FText Announcement;
};

/**
 * A kind of ship problem, as data: what it is called on the dashboard, what it reaches (lights,
 * doors, metro...), how it gets worse with the ship clock and what is announced.
 * Right click > Miscellaneous > Data Asset > IncidentDefinition. Start one with
 * UIncidentManager::TriggerIncidentFromDefinition (or a mission cue, a panel, the orchestrator...).
 */
UCLASS(BlueprintType)
class SHIPWORLD_API UIncidentDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Type of incident (Incident.Power, Incident.Leak, Incident.Fire...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident")
	FGameplayTag IncidentTag;

	/** Dashboard title ("Coupure de courant"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident|Display")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident|Display", meta = (MultiLine = true))
	FText Description;

	/** What fixes it, shown on the dashboard ("Rearm the substation breaker"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident|Display", meta = (MultiLine = true))
	FText ResolutionHint;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident|Display")
	TSoftObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident")
	EShipIncidentSeverity InitialSeverity = EShipIncidentSeverity::Minor;

	/** Systems reached from the start (Incident.AffectsSystem.Light, .Power, .Door, .Transit...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident")
	FGameplayTagContainer AffectedSystems;

	/** Resolves itself after this many game seconds (a short brown-out). 0 = must be fixed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident", meta = (ClampMin = "0"))
	float AutoResolveAfterSeconds = 0.f;

	/** Alarms (AShipAlarm) of the zone react to it, from their own minimum severity. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident|Alarm")
	bool bTriggersAlarm = true;

	/** Played on the speakers of the zone when it starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident|Announcement")
	TObjectPtr<USoundBase> AnnouncementSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident|Announcement", meta = (MultiLine = true))
	FText Announcement;

	/** Applied in order as the ship clock runs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident|Escalation")
	TArray<FIncidentEscalationStage> Escalation;

	/** How many times a spread can spread again (1 = the neighbours catch it, their neighbours don't). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident|Escalation", meta = (ClampMin = "0"))
	int32 MaxSpreadDepth = 1;

	/** Fixing the incident where it started also fixes the zones it spread to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident|Escalation")
	bool bResolvingSourceResolvesSpread = true;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("IncidentDefinition"), GetFName());
	}
};
