#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CombatSaveSettings.generated.h"

/** Project Settings > Game > Combat Save. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Combat Save"))
class COMBATSAVEBRIDGE_API UCombatSaveSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Attributes to save, by name, in any attribute set. Only values that move during the game: a maximum comes back with the character. */
	UPROPERTY(Config, EditAnywhere, Category = "Save")
	TArray<FName> SavedAttributes = { TEXT("Health") };
};
