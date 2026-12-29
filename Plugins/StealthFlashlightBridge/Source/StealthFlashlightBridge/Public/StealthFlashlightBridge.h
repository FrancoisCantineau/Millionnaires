#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "StealthFlashlightBridge.generated.h"

/** Project Settings > Game > Stealth: Flashlight. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Stealth: Flashlight"))
class STEALTHFLASHLIGHTBRIDGE_API UStealthFlashlightSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** How much a dimmed lamp shows, next to a full beam (1). */
	UPROPERTY(Config, EditAnywhere, Category = "Flashlight", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DimmedGlow = 0.4f;
};

/** Flashlight <-> stealth: dimmed, the lamp gives the player away from less far. */
UCLASS()
class STEALTHFLASHLIGHTBRIDGE_API UStealthFlashlightBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Update() const;

	FTimerHandle Timer;
};
