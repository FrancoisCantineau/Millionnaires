#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ProvisionsTypes.generated.h"

/** How much everyone gets a day. */
UENUM(BlueprintType)
enum class ERationLevel : uint8
{
	Full,
	Reduced,
	/** Enough to stay alive for a while. */
	Minimal
};

UENUM(BlueprintType)
enum class ECrewHungerStage : uint8
{
	Fed,
	Hungry,
	Starving
};

/** What time does to one kind of food. Losses are shares of what is stored. */
USTRUCT(BlueprintType)
struct PROVISIONS_API FProvisionSpoilRule
{
	GENERATED_BODY()

	/** Children included, but the most precise rule wins. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Provisions")
	FGameplayTag Resource;

	/** Share lost per game day in a cold store. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Provisions", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LossPerDayCold = 0.f;

	/** Share lost per game day anywhere else, or when the cold store has no power. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Provisions", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LossPerDayWarm = 0.2f;

	/** What it becomes (compost for a farm). Empty = nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Provisions")
	FGameplayTag Becomes;

	/** Units of it per unit lost. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Provisions", meta = (ClampMin = "0.0"))
	float BecomesRatio = 1.f;
};

USTRUCT()
struct PROVISIONS_API FProvisionsSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	ERationLevel Rations = ERationLevel::Full;

	UPROPERTY(SaveGame)
	float CrewHunger01 = 0.f;
};
