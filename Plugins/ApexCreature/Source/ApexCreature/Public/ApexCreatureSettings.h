#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "ApexCreatureSettings.generated.h"

class UApexCreatureDefinition;

/** Two zones it can travel between (both ways). */
USTRUCT(BlueprintType)
struct APEXCREATURE_API FApexZoneLink
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex")
	FGameplayTag A;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex")
	FGameplayTag B;

	bool IsValidLink() const { return A.IsValid() && B.IsValid() && A != B; }
};

/** Project Settings > Game > Apex Creature. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Apex Creature"))
class APEXCREATURE_API UApexCreatureSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	UPROPERTY(Config, EditAnywhere, Category = "Apex")
	bool bEnabled = true;

	/** The creature. Empty = the plugin does nothing. */
	UPROPERTY(Config, EditAnywhere, Category = "Apex")
	TSoftObjectPtr<UApexCreatureDefinition> Definition;

	/** Where it can go. No link at all = a game without zones: it comes straight to the player. */
	UPROPERTY(Config, EditAnywhere, Category = "Travel")
	TArray<FApexZoneLink> ZoneLinks;

	/** It never enters these zones (nor their child zones): the player's refuge. */
	UPROPERTY(Config, EditAnywhere, Category = "Travel")
	FGameplayTagContainer SafeZones;

	/** Every hunger source is multiplied by this (difficulty). */
	UPROPERTY(Config, EditAnywhere, Category = "Apex", meta = (ClampMin = "0.0"))
	float AppetiteMultiplier = 1.f;
};
