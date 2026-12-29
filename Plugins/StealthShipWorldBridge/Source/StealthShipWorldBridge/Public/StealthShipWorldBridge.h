#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "StealthShipWorldBridge.generated.h"

/** How loud the machines of a zone are. */
USTRUCT(BlueprintType)
struct STEALTHSHIPWORLDBRIDGE_API FZoneHum
{
	GENERATED_BODY()

	/** Zone, child zones included. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hum", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	/** Loudness it covers. 0.1 covers a crouched step or a breath. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hum", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Masking = 0.1f;
};

/** Project Settings > Game > Stealth: Ship. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Stealth: Ship"))
class STEALTHSHIPWORLDBRIDGE_API UStealthShipSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** In a zone with power that has no line below. */
	UPROPERTY(Config, EditAnywhere, Category = "Hum", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DefaultMasking = 0.05f;

	/** The most precise line wins. */
	UPROPERTY(Config, EditAnywhere, Category = "Hum", meta = (TitleProperty = "Zone"))
	TArray<FZoneHum> Zones;
};

/**
 * Ship <-> stealth: ventilation and machines hum where there is power, and cover the quiet noises. A power
 * cut takes the light away, and the noise that hid the player's own. Needs zone volumes.
 */
UCLASS()
class STEALTHSHIPWORLDBRIDGE_API UStealthShipWorldBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void AddHum(const FVector& Location, float& Masking) const;

	FDelegateHandle MaskingHandle;
};
