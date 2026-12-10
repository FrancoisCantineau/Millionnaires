#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SabotageShipWorldBridge.generated.h"

class UIncidentDefinition;
struct FEventContext;

/** Project Settings > Game > Sabotage Ship World. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Sabotage Ship World"))
class SABOTAGESHIPWORLDBRIDGE_API USabotageShipWorldSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Incident started by each kind of act in the act's zone. Sabotage.Act.Power without an entry
	 *  cuts the power (UIncidentManager::CutPower). */
	UPROPERTY(Config, EditAnywhere, Category = "Acts", meta = (ForceInlineRow))
	TMap<FGameplayTag, TSoftObjectPtr<UIncidentDefinition>> ActIncidents;

	/** Minor incident shown on the dashboard while an act is prepared ("Unauthorized access").
	 *  Give it an auto resolve time. Empty = no alert. */
	UPROPERTY(Config, EditAnywhere, Category = "Alert")
	TSoftObjectPtr<UIncidentDefinition> PreparationAlert;

	/** Chance that the alert shows for an act (not always: its absence must prove nothing). */
	UPROPERTY(Config, EditAnywhere, Category = "Alert", meta = (ClampMin = "0", ClampMax = "1"))
	float AlertChance = 0.6f;

	/** Culprits of these kinds never raise the alert (the ship's AI hides its own tracks). */
	UPROPERTY(Config, EditAnywhere, Category = "Alert")
	FGameplayTagContainer SilentSuspectKinds;
};

USTRUCT()
struct SABOTAGESHIPWORLDBRIDGE_API FSabotageIncidentsSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	TArray<FGuid> Sabotaged;

	UPROPERTY(SaveGame)
	FGuid Alert;
};

/**
 * PROJECT GLUE between Sabotage and ShipWorld.
 *  - Event.Sabotage.Committed: starts the act's incident in its zone (and remembers it was sabotage).
 *  - Event.Sabotage.Preparing: maybe an "unauthorized access" alert in the zone (resolved when the
 *    act is committed or interrupted). Silent for the kinds in SilentSuspectKinds.
 *  - Event.Incident.Resolved of a sabotaged incident: a note on the evidence board.
 * Saved (global record "SabotageIncidents"). Disable it and sabotage acts change nothing in the ship.
 */
UCLASS()
class SABOTAGESHIPWORLDBRIDGE_API USabotageShipWorldBridge : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** The incident was started by a sabotage act. */
	UFUNCTION(BlueprintPure, Category = "Sabotage")
	bool IsSabotaged(FGuid IncidentId) const { return Data.Sabotaged.Contains(IncidentId); }

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	FSabotageIncidentsSaveData Data;
	TArray<TPair<FGameplayTag, FDelegateHandle>> Handles;

	void HandlePreparing(const FEventContext& Context);
	void HandleCommitted(const FEventContext& Context);
	void HandleActEnded(const FEventContext& Context);
	void HandleIncidentResolved(const FEventContext& Context);
	void ClearAlert();
	static FGameplayTag FindChildOf(const FGameplayTagContainer& Tags, const FGameplayTag& Parent);
};
