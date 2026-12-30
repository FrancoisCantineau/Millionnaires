#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Interfaces/InputReceiverInterface.h"
#include "Core/ISaveable.h"
#include "FlashlightEquipmentComponent.generated.h"

class USpotLightComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBatteryChanged, float, NewPercentage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFlashlightToggled, bool, bLightOn);

/** Saved flashlight state. */
USTRUCT()
struct FLASHLIGHT_API FFlashlightSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	float BatteryCharge = 0.f;

	UPROPERTY()
	bool bEquipped = false;

	UPROPERTY()
	bool bOn = false;

	UPROPERTY()
	bool bDimmed = false;
};

/**
 * A battery-powered flashlight carried by its owner. Creates a spot light attached to the owner's
 * camera (or root), drains the battery while on and dims the light as it empties.
 *
 * Two ways to make it last: dimmed (weaker, shorter, lasts longer, seen from less far), and a hand crank for
 * a nearly dead battery (slow, noisy, only a little charge, so nobody is ever stuck in the dark).
 *
 * Reacts to ToggleInputTag, DimInputTag and CrankInputTag (held) when the owner forwards its input (IInputReceiverInterface).
 * Add it to the character in Blueprint; remove it and there is simply no flashlight.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class FLASHLIGHT_API UFlashlightEquipmentComponent : public UActorComponent, public IInputReceiverInterface, public ISaveable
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

	/** Input tag that dims the light or gives it back its full beam. Defaults to Action.Flashlight.Dim. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight")
	FGameplayTag DimInputTag;

	/** Input tag that turns the crank while held. Defaults to Action.Flashlight.Crank. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight")
	FGameplayTag CrankInputTag;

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

	// --- Dimmed ---

	/** Intensity once dimmed, as a part of the full beam. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Dimmed", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DimIntensityScale = 0.25f;

	/** Reach once dimmed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Dimmed", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DimRangeScale = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Dimmed", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DimDrainScale = 0.4f;

	// --- Crank ---

	/** Percent given back per second of cranking. 0 = no crank. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Crank", meta = (ClampMin = "0.0"))
	float CrankPerSecond = 2.5f;

	/** The crank never charges beyond this percentage: a real battery stays worth finding. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Crank", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float CrankMaxPercent = 25.f;

	/** For the AI, every CrankNoiseInterval seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Crank", meta = (ClampMin = "0.0"))
	float CrankLoudness = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Crank", meta = (ClampMin = "0.1", Units = "s"))
	float CrankNoiseInterval = 0.8f;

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

	/** Works lit or not: the next light is dimmed too. */
	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void SetDimmed(bool bNewDimmed);

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	bool IsDimmed() const { return bDimmed; }

	/** Starts turning the crank, until StopCrank or until it can give no more. False if it is no use. */
	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	bool StartCrank();

	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void StopCrank();

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	bool IsCranking() const { return bCranking; }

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

	/**
	 * Something disturbs the light (a creature close by, an electrical surge): it crackles for Duration
	 * seconds. Strength 0..1: how often it drops and how deep. The higher the strength, the more often the
	 * spot really goes to 0 for an instant (creatures that read real light intensity see it go dark).
	 * The light stays "on" for the game (IsOn). A stronger or longer call extends the current one.
	 */
	UFUNCTION(BlueprintCallable, Category = "Flashlight|Flicker")
	void Interfere(float Duration = 1.5f, float Strength = 1.f);

	/** Same as Interfere (older name). */
	UFUNCTION(BlueprintCallable, Category = "Flashlight|Flicker", meta = (DeprecatedFunction, DeprecationMessage = "Use Interfere."))
	void ApplyInterference(float Duration = 2.f, float Strength = 0.6f) { Interfere(Duration, Strength); }

	/** Listen to Event.Threat.Disturb on the event bus (Sender = creature, Location = where it is).
	 *  Inside InterferenceRadius the light is disturbed, harder the closer the threat. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Flicker")
	bool bListenToThreatDisturb = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Flicker", meta = (ClampMin = "0.0", Units = "cm"))
	float InterferenceRadius = 1200.f;

	/** Duration of a disturbance caused by Event.Threat.Disturb (Magnitude, if > 0, overrides it). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Flicker", meta = (ClampMin = "0.0", Units = "s"))
	float ThreatInterferenceDuration = 1.5f;

	UFUNCTION(BlueprintPure, Category = "Flashlight|Flicker")
	bool IsDisturbed() const;

	/** 0..1: how much of a disturbance the light shrugs off (a shielded lamp). 0.5 = disturbances half as strong
	 *  and a quarter shorter; 1 = never disturbed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Flicker", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InterferenceResistance = 0.f;

	/** Pushes the light settings (cone angles, attenuation radius, intensity) to the spot light after changing
	 *  them at runtime (upgrades, a lens found...). Keeps the charge, clamped to MaxBatteryCharge. */
	UFUNCTION(BlueprintCallable, Category = "Flashlight|Light")
	void ApplyLightSettings();

	/** Under this battery percentage the light starts to stutter, more and more often. 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Flicker", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float LowBatteryFlickerThreshold = 15.f;

	/** Dips per second when the battery is nearly empty (fewer just under the threshold). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Flicker", meta = (ClampMin = "0.0"))
	float LowBatteryFlickerRate = 2.5f;

	/** Publish Event.Flashlight.On / Off on the gameplay event bus (the owner is the Sender). AI and
	 *  ambience can react without knowing this plugin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight")
	bool bPublishOnEventBus = true;

	//~ ISaveable (battery, equipped, on) - saved with the player by the Persistent Actor component
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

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

	/** Event.Flashlight.BatteryLow / BatteryEmpty already published for the current crossing. */
	bool bLowBatteryAnnounced = false;
	bool bEmptyBatteryAnnounced = false;

	UPROPERTY(Transient)
	bool bDimmed = false;

	bool bCranking = false;
	float CrankNoiseCountdown = 0.f;

	FInputPressFilter TogglePress;
	FInputPressFilter DimPress;

	void CreateLightComponent();
	void UpdateLightIntensity();
	void ApplyRange();
	void TickCrank(float DeltaTime);
	void BroadcastBattery();
	void PublishToggle(bool bOn) const;
	void HandleThreatDisturb(const struct FEventContext& Context);

	FDelegateHandle ThreatDisturbHandle;

	/** 0..1 multiplier applied to the intensity for flicker (1 = steady). */
	float ComputeFlicker(float DeltaTime);

	float InterferenceEndTime = -1.f;
	float InterferenceStrength = 0.f;
	/** End time of the current dip and its depth. */
	float DipEndTime = -1.f;
	float DipFactor = 1.f;
};
