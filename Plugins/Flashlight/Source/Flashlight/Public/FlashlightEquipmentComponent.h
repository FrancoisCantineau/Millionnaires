#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Interfaces/InputReceiverInterface.h"
#include "FlashlightEquipmentComponent.generated.h"

class USpotLightComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBatteryChanged, float, NewPercentage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFlashlightToggled, bool, bLightOn);

/**
 * A battery-powered flashlight carried by its owner. Creates a spot light attached to the owner's
 * camera (or root), drains the battery while on and dims the light as it empties.
 *
 * Reacts to ToggleInputTag when the owner forwards its input (IInputReceiverInterface).
 * Add it to the character in Blueprint; remove it and there is simply no flashlight.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class FLASHLIGHT_API UFlashlightEquipmentComponent : public UActorComponent, public IInputReceiverInterface
{
	GENERATED_BODY()

public:
	UFlashlightEquipmentComponent();

	/** Battery percentage (0-100) after any change. */
	UPROPERTY(BlueprintAssignable, Category = "Flashlight")
	FOnBatteryChanged OnBatteryChanged;

	UPROPERTY(BlueprintAssignable, Category = "Flashlight")
	FOnFlashlightToggled OnToggled;

	/** If true the owner starts with the flashlight in hand. Otherwise call EquipFlashlight. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight")
	bool bStartEquipped = true;

	/** Input tag that toggles the light. Defaults to Action.Flashlight.Toggle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight")
	FGameplayTag ToggleInputTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Battery", meta = (ClampMin = "1.0"))
	float MaxBatteryCharge = 100.0f;

	/** Charge lost per second while on. Default: a full battery lasts one minute. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Battery", meta = (ClampMin = "0.0"))
	float DrainRate = 1.667f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Light")
	float MaxIntensity = 5000.0f;

	/** Intensity when the battery is almost empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Light")
	float MinIntensity = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Light")
	float OuterConeAngle = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Light")
	float InnerConeAngle = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Light")
	float AttenuationRadius = 3000.0f;

	/** Offset from the attach point (camera). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Light")
	FVector LightOffset = FVector(50.0f, 0.0f, 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void EquipFlashlight(float InitialBatteryCharge = 100.0f);

	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void UnequipFlashlight();

	/** Adds Amount of charge (or fills it). Works even when unequipped (spare battery in the bag). */
	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void RechargeBattery(float Amount, bool bFullRecharge = false);

	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void ToggleFlashlight();

	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void TurnOn();

	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void TurnOff();

	/** Battery level in percent (0-100). */
	UFUNCTION(BlueprintPure, Category = "Flashlight")
	float GetBatteryPercentage() const;

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	float GetBatteryCharge() const { return CurrentBatteryCharge; }

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	bool IsFlashlightEquipped() const { return bIsEquipped; }

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	bool IsOn() const { return bIsOn; }

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	USpotLightComponent* GetSpotLight() const { return SpotLightComponent; }

	//~ IInputReceiverInterface
	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> SpotLightComponent;

	UPROPERTY(Transient)
	float CurrentBatteryCharge = 100.0f;

	UPROPERTY(Transient)
	bool bIsOn = false;

	UPROPERTY(Transient)
	bool bIsEquipped = false;

	FInputPressFilter TogglePress;

	void CreateLightComponent();
	void UpdateLightIntensity();
	void BroadcastBattery();
};
