#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ApexCreatureFlashlightBridge.generated.h"

class UApexCreatureSubsystem;
class UFlashlightEquipmentComponent;
struct FEventContext;

/**
 * Apex creature -> the player's flashlight: the closer it is, the brighter the beam and the faster
 * the battery goes (its first warning, and a trap: the light calls it). Being caught empties part
 * of the battery and leaves the lamp stuttering.
 * Tuning in DefaultGame.ini, section [/Script/ApexCreatureFlashlightBridge.ApexCreatureFlashlightBridge].
 */
UCLASS(Config = Game)
class APEXCREATUREFLASHLIGHTBRIDGE_API UApexCreatureFlashlightBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Extra brightness at full presence (0.8 = +80 %). */
	UPROPERTY(Config)
	float BrightnessBoost = 0.8f;

	/** Extra battery drain at full presence (1.5 = two and a half times as fast). */
	UPROPERTY(Config)
	float DrainBoost = 1.5f;

	/** Battery taken when it catches the player. */
	UPROPERTY(Config)
	float TouchBatteryLoss = 60.f;

	/** Seconds of stutter after that. */
	UPROPERTY(Config)
	float TouchFlickerSeconds = 4.f;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Update();
	void Restore();
	void HandleTouched(const FEventContext& Context);

	TWeakObjectPtr<UApexCreatureSubsystem> Apex;
	TWeakObjectPtr<UFlashlightEquipmentComponent> Boosted;
	/** The lamp's own values, and what was written over them. */
	float BaseIntensity = 0.f;
	float BaseDrain = 0.f;
	float WrittenIntensity = 0.f;
	float WrittenDrain = 0.f;
	FDelegateHandle TouchedHandle;
	FTimerHandle UpdateTimer;
};
