#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "HydroponicsTypes.generated.h"

UENUM(BlueprintType)
enum class EHydroBedState : uint8
{
	Empty,
	Growing,
	/** Ready: harvest it before it withers. */
	Ripe,
	/** Lost: clear it to plant again. */
	Dead
};

/** What stops a farm from growing well. */
UENUM(BlueprintType)
enum class EHydroTrouble : uint8
{
	Water,
	Light,
	Nutrients,
	Infestation
};

/** Something that can be grown (Project Settings > Hydroponics). */
USTRUCT(BlueprintType)
struct HYDROPONICS_API FHydroCrop
{
	GENERATED_BODY()

	/** Unique name, kept in saves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crop")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crop")
	FText DisplayName;

	/** What a harvest gives (Resource.Food.Fresh...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crop")
	FGameplayTag Produce;

	/** Units given by one healthy bed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crop", meta = (ClampMin = "0.0"))
	float Yield = 3.f;

	/** Game hours from seed to ripe in good conditions. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crop", meta = (ClampMin = "0.5"))
	float GrowHours = 36.f;

	/** Game hours a ripe bed waits before it is lost. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crop", meta = (ClampMin = "0.5"))
	float RipeHours = 48.f;

	/** Water and nutrients used, compared with the others (1 = normal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crop", meta = (ClampMin = "0.0"))
	float Appetite = 1.f;
};

/** A farm of the game (Project Settings > Hydroponics). */
USTRUCT(BlueprintType)
struct HYDROPONICS_API FHydroFarmConfig
{
	GENERATED_BODY()

	/** Where it is. One farm per zone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farm")
	FGameplayTag Zone;

	/** How many beds it has. Placed beds (AHydroponicBed) show them; the farm works without any. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farm", meta = (ClampMin = "1", ClampMax = "64"))
	int32 Beds = 6;

	/** Off = somebody has to restart it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farm")
	bool bRunningAtStart = false;

	/** Planted when it starts. Empty = the first crop of the list. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farm")
	FName StartCrop;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farm", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StartWater01 = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farm", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StartNutrients01 = 0.6f;
};

/** One bed, live and saved. */
USTRUCT(BlueprintType)
struct HYDROPONICS_API FHydroBed
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hydroponics")
	FName Crop;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hydroponics")
	EHydroBedState State = EHydroBedState::Empty;

	/** 0 = just planted, 1 = ripe. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hydroponics")
	float Growth01 = 0.f;

	/** 0 = dies. A sick bed also gives less. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hydroponics")
	float Health01 = 1.f;

	/** Ripe: game hours left before it is lost. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hydroponics")
	float RipeHoursLeft = 0.f;

	/** Ripe: units still on it. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hydroponics")
	float Units = 0.f;
};

/** One farm, live and saved. */
USTRUCT(BlueprintType)
struct HYDROPONICS_API FHydroFarm
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hydroponics")
	FGameplayTag Zone;

	/** Pumps and lights were restarted. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hydroponics")
	bool bRunning = false;

	/** Planted in every bed that becomes free. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hydroponics")
	FName NextCrop;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hydroponics")
	float Water01 = 0.f;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hydroponics")
	float Nutrients01 = 0.f;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hydroponics")
	TArray<FHydroBed> Beds;
};

/** A farm at a glance: dashboards, bridges. */
USTRUCT(BlueprintType)
struct HYDROPONICS_API FHydroFarmReport
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	FGameplayTag Zone;

	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	bool bRunning = false;

	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	bool bPowered = true;

	/** The mains bring water (the pumps also need power). */
	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	bool bWaterSupply = true;

	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	float Water01 = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	float Nutrients01 = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	float Infestation01 = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	int32 Growing = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	int32 Ripe = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	int32 Dead = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	int32 Beds = 0;

	/** Units ready to be picked. */
	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	float RipeUnits = 0.f;

	/** Speed of the growth now, 1 = perfect conditions. */
	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	float Speed01 = 0.f;

	/** Game hours before the next bed is ripe at this speed, -1 if none will. */
	UPROPERTY(BlueprintReadOnly, Category = "Hydroponics")
	float HoursToRipe = -1.f;
};

USTRUCT()
struct HYDROPONICS_API FHydroponicsSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	TArray<FHydroFarm> Farms;
};
