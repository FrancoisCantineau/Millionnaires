#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UObject/SoftObjectPtr.h"
#include "ItemSystemSettings.generated.h"

class UStaticMesh;

/** Project Settings > Game > Item System. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Item System"))
class ITEMSYSTEM_API UItemSystemSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Shown for an item on the floor that has no World Mesh of its own: without it, it could not be seen. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Items")
	TSoftObjectPtr<UStaticMesh> DefaultMesh;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Items", meta = (ClampMin = "0.01"))
	float DefaultMeshScale = 1.f;
};
