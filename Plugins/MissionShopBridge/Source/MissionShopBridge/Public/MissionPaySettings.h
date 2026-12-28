#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MissionPaySettings.generated.h"

class UItemDefinition;

/** Project Settings > Game > Mission Pay. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Mission Pay"))
class MISSIONSHOPBRIDGE_API UMissionPaySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Item with a Currency fragment given for the money of a mission. Empty = nothing is paid. */
	UPROPERTY(Config, EditAnywhere, Category = "Pay")
	TSoftObjectPtr<UItemDefinition> CurrencyItem;
};
