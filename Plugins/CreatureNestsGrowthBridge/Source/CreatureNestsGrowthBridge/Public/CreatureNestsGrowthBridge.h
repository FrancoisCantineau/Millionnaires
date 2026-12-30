#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "OrganicGrowthTypes.h"
#include "CreatureNestsGrowthBridge.generated.h"

class UCreatureNestDefinition;
class UCreatureNestSubsystem;
class UOrganicGrowthSubsystem;
struct FEventContext;

/** Project Settings > Game > Creature Nests: Organic Growth. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Creature Nests: Organic Growth"))
class CREATURENESTSGROWTHBRIDGE_API UCreatureNestsGrowthSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Nests of a zone at growth level 1 grow this much faster (scaled by the level, 1 = no effect). */
	UPROPERTY(Config, EditAnywhere, Category = "Growth feeds nests", meta = (ClampMin = "0.0"))
	float NestGrowthAtFull = 1.4f;

	/** Nest laid (unknown, just seeded) in a zone the growth has just swallowed, if no nest is there. Empty = none. */
	UPROPERTY(Config, EditAnywhere, Category = "Growth feeds nests")
	TSoftObjectPtr<UCreatureNestDefinition> HatchDefinition;

	/** Growth speed added to a zone per point of nest pressure (0.15 = +15 %). */
	UPROPERTY(Config, EditAnywhere, Category = "Nests feed the growth", meta = (ClampMin = "0.0"))
	float GrowthPerPressure = 0.15f;

	/** The growth of a zone is never sped up more than this by its nests. */
	UPROPERTY(Config, EditAnywhere, Category = "Nests feed the growth", meta = (ClampMin = "1.0"))
	float MaxGrowthMultiplier = 1.4f;

	/** Level per game hour a mature nest brings to its zone while it is under SeedUpToLevel. 0 = none. */
	UPROPERTY(Config, EditAnywhere, Category = "Nests feed the growth", meta = (ClampMin = "0.0"))
	float SporesPerHour = 0.03f;

	/** Nests alone never take a zone past this level (keep it under the Creeping stage). */
	UPROPERTY(Config, EditAnywhere, Category = "Nests feed the growth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SeedUpToLevel = 0.12f;

	/** Fire damage to every nest of a zone burnt back, per whole level removed (0.3 removed = 30 % of it). */
	UPROPERTY(Config, EditAnywhere, Category = "Fire", meta = (ClampMin = "0.0"))
	float NestDamagePerLevelBurnt = 600.f;

	/** Burns that remove less than this leave nests alone (one membrane burnt with a torch). */
	UPROPERTY(Config, EditAnywhere, Category = "Fire", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinLevelBurnt = 0.1f;

	/** Fire damage of the growth torch on a nest it touches, per point of its burn damage. 0 = none. */
	UPROPERTY(Config, EditAnywhere, Category = "Fire", meta = (ClampMin = "0.0"))
	float TorchDamageScale = 0.5f;
};

/**
 * PROJECT GLUE between CreatureNests and OrganicGrowth: they feed each other.
 *  - Nests grow faster in infested zones, and a zone that gets consumed hatches a nest.
 *  - Nests speed the growth of their zone up; mature ones bring spores to clean zones (stains only).
 *  - A zone burnt back (Event.Growth.Scorched) burns its nests.
 *  - The growth torch burns the nests its flame touches.
 * Nests only act on areas the growth already knows (Project Settings > Organic Growth).
 * Disable this plugin and nests and growth ignore each other.
 */
UCLASS()
class CREATURENESTSGROWTHBRIDGE_API UCreatureNestsGrowthBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Source name of the modifiers this bridge sets on both sides. */
	static const FName ModifierSource;

private:
	UFUNCTION()
	void HandleGrowthStepped(float GameHours);

	UFUNCTION()
	void HandleGrowthChanged();

	UFUNCTION()
	void HandleStageChanged(FGameplayTag Area, EGrowthStage NewStage, EGrowthStage OldStage);

	void HandleScorched(const FEventContext& Context);
	void HandleTorchTouched(AActor* TorchOwner, AActor* Target, float Damage);

	/** Growth level -> speed of the nests of each area. */
	void RefreshNestSpeed();

	/** Nest pressure -> speed of the growth of each area. */
	void RefreshGrowthSpeed();

	/** The growth area holding Zone: itself, else its closest parent. Empty if the growth knows none. */
	static FGameplayTag FindArea(const UOrganicGrowthSubsystem& Growth, FGameplayTag Zone);

	TWeakObjectPtr<UCreatureNestSubsystem> BoundNests;
	TWeakObjectPtr<UOrganicGrowthSubsystem> BoundGrowth;
	FDelegateHandle ScorchedHandle;
	FDelegateHandle TorchHandle;

	/** Areas whose nests got a speed modifier. */
	TSet<FGameplayTag> SpedAreas;
};
