#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "HydroponicsTypes.h"
#include "HydroponicsSettings.generated.h"

/** Project Settings > Game > Hydroponics. Hours are game hours of the game clock. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Hydroponics"))
class HYDROPONICS_API UHydroponicsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	static const UHydroponicsSettings* Get() { return GetDefault<UHydroponicsSettings>(); }

	/** What can be grown. The first one is planted by default. */
	UPROPERTY(Config, EditAnywhere, Category = "Content", meta = (TitleProperty = "Id"))
	TArray<FHydroCrop> Crops;

	UPROPERTY(Config, EditAnywhere, Category = "Content", meta = (TitleProperty = "Zone"))
	TArray<FHydroFarmConfig> Farms;

	/** Beds planted together (restart, tending) do not ripen together: the last one starts this far ahead. */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "0.0", ClampMax = "0.9"))
	float PlantingSpread01 = 0.5f;

	/** Game seconds between two steps. */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "5.0"))
	float StepGameSeconds = 15.f;

	/** Hours for the pumps to fill an empty tank. */
	UPROPERTY(Config, EditAnywhere, Category = "Water", meta = (ClampMin = "0.1"))
	float TankFillHours = 6.f;

	/** Hours a full tank lasts with every bed planted and no pump. */
	UPROPERTY(Config, EditAnywhere, Category = "Water", meta = (ClampMin = "0.1"))
	float TankLastsHours = 16.f;

	/** Hours full nutrients last with every bed growing at full speed. */
	UPROPERTY(Config, EditAnywhere, Category = "Nutrients", meta = (ClampMin = "0.1"))
	float NutrientsLastHours = 60.f;

	/** Growth speed without any nutrients left (1 = they do not matter). */
	UPROPERTY(Config, EditAnywhere, Category = "Nutrients", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SpeedWithoutNutrients = 0.35f;

	/** Nutrients given by one unit of compost. */
	UPROPERTY(Config, EditAnywhere, Category = "Nutrients", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float NutrientsPerCompost = 0.2f;

	/** Nutrients given by a dead bed when it is cleared. */
	UPROPERTY(Config, EditAnywhere, Category = "Nutrients", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float NutrientsPerDeadBed = 0.05f;

	/** Hours before healthy crops die without water. */
	UPROPERTY(Config, EditAnywhere, Category = "Losses", meta = (ClampMin = "0.1"))
	float DryDeathHours = 18.f;

	/** Hours before healthy crops die in the dark. */
	UPROPERTY(Config, EditAnywhere, Category = "Losses", meta = (ClampMin = "0.1"))
	float DarkDeathHours = 40.f;

	/** From this infestation the crops get sick. Below, they only grow slower. */
	UPROPERTY(Config, EditAnywhere, Category = "Losses", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SickFromInfestation = 0.5f;

	/** Hours before healthy crops die in a completely infested farm. */
	UPROPERTY(Config, EditAnywhere, Category = "Losses", meta = (ClampMin = "0.1"))
	float InfestedDeathHours = 24.f;

	/** Hours for sick crops to recover in good conditions. */
	UPROPERTY(Config, EditAnywhere, Category = "Losses", meta = (ClampMin = "0.1"))
	float RecoveryHours = 24.f;

	/** Under this, water or nutrients are announced as a trouble. */
	UPROPERTY(Config, EditAnywhere, Category = "Losses", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TroubleBelow01 = 0.2f;
};
