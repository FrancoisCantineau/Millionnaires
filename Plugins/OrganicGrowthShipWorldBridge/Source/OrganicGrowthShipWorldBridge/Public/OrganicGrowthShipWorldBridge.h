#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "OrganicGrowthTypes.h"
#include "OrganicGrowthShipWorldBridge.generated.h"

class UIncidentDefinition;
class UOrganicGrowthSubsystem;

/** How one kind of incident changes the growth of its zone. */
USTRUCT(BlueprintType)
struct ORGANICGROWTHSHIPWORLDBRIDGE_API FGrowthIncidentRule
{
	GENERATED_BODY()

	/** Incident type (children included: Incident.Power reaches Incident.Power.Substation). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (Categories = "Incident"))
	FGameplayTag IncidentTag;

	/** Growth speed in the zone while the incident lasts (1 = unchanged, 0 = stops). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (ClampMin = "0.0"))
	float RateMultiplier = 1.f;

	/** Growth added once to the zone when the incident starts (spores let in). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SeedOnStart = 0.f;

	/** Growth burnt once in the zone when the incident starts (a fire). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ScorchOnStart = 0.f;
};

/** What the growth breaks at one stage. */
USTRUCT(BlueprintType)
struct ORGANICGROWTHSHIPWORLDBRIDGE_API FGrowthDamageRule
{
	GENERATED_BODY()

	/** From this stage of the zone... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth")
	EGrowthStage Stage = EGrowthStage::Overgrown;

	/** ...the zone has an incident of this severity... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth")
	EShipIncidentSeverity Severity = EShipIncidentSeverity::Minor;

	/** ...that reaches these systems (Incident.AffectsSystem.Light, .Door, .Power...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (Categories = "Incident.AffectsSystem"))
	FGameplayTagContainer AffectedSystems;
};

/** Project Settings > Game > Organic Growth: Ship. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Organic Growth: Ship"))
class ORGANICGROWTHSHIPWORLDBRIDGE_API UOrganicGrowthShipWorldSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UOrganicGrowthShipWorldSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Ship World's zone neighbours (Project Settings > Ship World > Zones) become growth links. */
	UPROPERTY(Config, EditAnywhere, Category = "Zones")
	bool bImportZoneNeighbours = true;

	/** How incidents change the growth. */
	UPROPERTY(Config, EditAnywhere, Category = "Incidents", meta = (TitleProperty = "IncidentTag"))
	TArray<FGrowthIncidentRule> IncidentRules;

	/** What the growth breaks, by stage (the highest stage reached wins). Empty = it breaks nothing. */
	UPROPERTY(Config, EditAnywhere, Category = "Damage", meta = (TitleProperty = "Stage"))
	TArray<FGrowthDamageRule> DamageRules;

	/** Title, description and hint of the damage incident on the dashboard (made by
	 *  organic_growth_setup.py). Empty = shown by its tag. */
	UPROPERTY(Config, EditAnywhere, Category = "Damage")
	TSoftObjectPtr<UIncidentDefinition> DamageIncidentDefinition;

	/** Game hours a repaired zone stays working before the growth chokes it again. */
	UPROPERTY(Config, EditAnywhere, Category = "Damage", meta = (ClampMin = "0.0"))
	float RepairHoldHours = 3.f;

	/** Level burnt off the zone by a repair (player or Dispatch team), which also stops its growth for
	 *  RepairHoldHours. 0 = a repair only clears the equipment. */
	UPROPERTY(Config, EditAnywhere, Category = "Damage", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RepairLevelDrop = 0.12f;
};

/**
 * PROJECT GLUE between OrganicGrowth and ShipWorld.
 *  - Incidents change the growth of their zone (rules above): a power cut (darkness, no
 *    ventilation) speeds it up, a fire burns it back and stops it, a hull breach chills it.
 *  - The growth damages the ship: a zone that reaches a damage rule's stage gets an
 *    Incident.Growth that reaches the rule's systems (lights first, then doors and power). Its
 *    receivers react like to any incident (emergency lights, doors stuck, dashboard, deck map).
 *    The player can repair it (it is resolved like any incident): the zone works again for
 *    RepairHoldHours and loses RepairLevelDrop, then chokes again if the growth is still there. Burning the growth back
 *    under the stage resolves it for good.
 *  - Ship World's zone neighbours become growth links.
 * Disable this plugin and the growth and the ship ignore each other.
 */
UCLASS()
class ORGANICGROWTHSHIPWORLDBRIDGE_API UOrganicGrowthShipWorldBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Source name of this bridge's rate multipliers in UOrganicGrowthSubsystem. */
	static const FName ModifierSource;

	/** Re-reads every incident and updates the growth multipliers. */
	void RefreshRateModifiers();

	/** Raises, changes or resolves the damage incidents to match the growth. */
	void RefreshDamage();

private:
	UFUNCTION()
	void HandleIncidentTriggered(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentResolved(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentsRestored();

	UFUNCTION()
	void HandleStageChanged(FGameplayTag Area, EGrowthStage NewStage, EGrowthStage OldStage);

	UFUNCTION()
	void HandleGrowthStepped(float GameHours);

	UFUNCTION()
	void HandleGrowthRestored();

	void ImportZoneNeighbours();
	const FGrowthIncidentRule* FindRule(const FGameplayTag& IncidentTag) const;
	const FGrowthDamageRule* FindDamageRule(EGrowthStage Stage) const;
	/** Growth areas an incident placed on Zone reaches (inside it, or containing it). */
	TArray<FGameplayTag> GetAreasReachedBy(const FGameplayTag& Zone) const;
	void RebuildOwnIncidents();
	double Now() const;

	TWeakObjectPtr<UIncidentManager> Incidents;
	TWeakObjectPtr<UOrganicGrowthSubsystem> Growth;

	/** Incidents already seeded or scorched (OnIncidentTriggered fires again on escalation). */
	TSet<FGuid> HandledIncidents;

	/** Damage incident raised by this bridge per growth area, and the stage it was raised for. */
	struct FOwnIncident
	{
		FGuid IncidentID;
		EGrowthStage Stage = EGrowthStage::None;
	};
	TMap<FGameplayTag, FOwnIncident> OwnIncidents;

	/** Zones repaired by the player: no damage incident before this game time. */
	TMap<FGameplayTag, double> RepairedUntil;

	/** True while this bridge resolves its own incidents (not a repair). */
	bool bResolvingOwn = false;
};
