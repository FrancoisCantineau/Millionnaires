#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Interfaces/InputReceiverInterface.h"
#include "MovementSpeedConfig.h"
#include "SpeedProfileComponent.generated.h"

/**
 * Named movement speeds for any character (player or enemy). Values come from a shared
 * MovementSpeedConfig asset, so every actor of an archetype is tuned in one place.
 *
 * - SpeedProfile: the EXCLUSIVE current intent (Walk / Run / Patrol / Chase...), one at a time.
 * - Speed modifiers: COMBINABLE constraints (Injured, Mud, Slowed) stacking on the profile.
 *   Final speed = profile speed x all active multipliers, clamped to the lowest active cap.
 *
 * Player use: set DefaultProfile (walk) and SprintProfile (run); the component reacts to
 * SprintInputTag when the pawn forwards its input (hold to run). SpeedChangeTime smooths changes.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class MOVEMENTSPEEDSYSTEM_API USpeedProfileComponent : public UActorComponent, public IInputReceiverInterface
{
	GENERATED_BODY()

public:
	USpeedProfileComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Speed")
	TObjectPtr<UMovementSpeedConfig> SpeedConfig;

	/** Profile applied at BeginPlay and when sprint is released. Empty = leave the speed alone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Speed", meta = (Categories = "Movement.Profile"))
	FGameplayTag DefaultProfile;

	/** Seconds to reach a new speed. 0 = instant. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Speed", meta = (ClampMin = "0.0"))
	float SpeedChangeTime = 0.0f;

	/** Input tag that makes the owner run while held (forwarded by the pawn). Defaults to Action.Sprint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Speed|Sprint")
	FGameplayTag SprintInputTag;

	/** Profile used while the sprint input is held. Empty = no sprint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Speed|Sprint", meta = (Categories = "Movement.Profile"))
	FGameplayTag SprintProfile;

	/** Sets the exclusive base profile. Returns false if SpeedConfig is unset or has no such profile. */
	UFUNCTION(BlueprintCallable, Category = "Speed")
	bool SetSpeedProfile(FGameplayTag ProfileTag);

	/** Adds a combinable modifier (e.g. Status.Injured, Surface.Mud). */
	UFUNCTION(BlueprintCallable, Category = "Speed")
	void AddSpeedModifier(FGameplayTag ModifierTag);

	UFUNCTION(BlueprintCallable, Category = "Speed")
	void RemoveSpeedModifier(FGameplayTag ModifierTag);

	UFUNCTION(BlueprintPure, Category = "Speed")
	FGameplayTag GetCurrentProfile() const { return CurrentProfile; }

	UFUNCTION(BlueprintPure, Category = "Speed")
	bool IsSprinting() const { return bSprintHeld; }

	//~ IInputReceiverInterface
	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient)
	FGameplayTag CurrentProfile;

	UPROPERTY(Transient)
	TSet<FGameplayTag> ActiveModifiers;

	float TargetSpeed = 0.0f;
	float StartSpeed = 0.0f;
	float BlendElapsed = 0.0f;
	bool bSprintHeld = false;

	/** Recomputes profile speed x multipliers, clamped to the lowest active cap, and applies it. */
	void RecalculateSpeed();
	void ApplySpeed(float Speed);
};
