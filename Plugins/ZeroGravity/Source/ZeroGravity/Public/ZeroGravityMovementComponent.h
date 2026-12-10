#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Interfaces/InputReceiverInterface.h"
#include "ZeroGravityTypes.h"
#include "ZeroGravityMovementComponent.generated.h"

class ACharacter;
class AController;
class APawn;
class UCharacterMovementComponent;
class UPrimitiveComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnZeroGravityBodyChanged, bool, bWeightless);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnZeroGravityImpact, float, ImpactSpeed);

/**
 * Makes a character float when its area loses gravity (Zero Gravity Volume). Add it in Blueprint
 * to the player and to any AI character that should notice. Nothing happens outside weightless areas.
 *
 * Player (Response Float, player controlled), with the input the pawn forwards:
 * - Move: toward where the camera looks (up and down included). Full control only within reach of a
 *   surface (you pull yourself along it); away from everything you barely steer (FreeAcceleration).
 * - Push off (Jump by default): launch toward where you look; facing a wall, you push away from it.
 * - Grab (Crouch held by default): near a surface, brake hard and hold on.
 * - Thrusters (Sprint held by default): small suit jets with a reserve that refills while you touch a
 *   surface. Sprint with no direction = stabilise (brake). Avoids being stuck in mid-air.
 * - The camera never rolls (motion sickness): the body stays upright, only the view turns.
 * - Hitting a wall fast bounces a little; very fast (or landing from high when gravity comes back)
 *   fires OnImpact and Event.Gravity.Impact (a bridge turns it into damage).
 *
 * AI: Float = swims clumsily toward its path (low acceleration, some braking); Cling = keeps walking
 * as if nothing happened. Either can be launched with PushOff (a creature leaping across the room).
 *
 * Pauses by itself while another feature drives the body: a ladder or duct context owns the input,
 * movement disabled (frozen creature, dead), custom movement mode.
 */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent, DisplayName = "Zero Gravity Movement"))
class ZEROGRAVITY_API UZeroGravityMovementComponent : public UActorComponent, public IInputReceiverInterface
{
	GENERATED_BODY()

public:
	UZeroGravityMovementComponent();

	// ---- Body ----

	/** How this body reacts to weightlessness. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zero Gravity")
	EZeroGravityResponse Response = EZeroGravityResponse::Float;

	/** Top speed while floating (cm/s). Push-offs and recoil may go above it, input never does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity", meta = (ClampMin = "0.0"))
	float MaxSpeed = 600.0f;

	/** Upward speed given when gravity fails under the feet, so the body visibly lifts off (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity", meta = (ClampMin = "0.0"))
	float LiftOffSpeed = 35.0f;

	// ---- Player controls ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Input")
	FGameplayTag MoveInputTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Input")
	FGameplayTag PushOffInputTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Input")
	FGameplayTag GrabInputTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Input")
	FGameplayTag ThrustInputTag;

	/** Acceleration while a surface is within reach (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Player", meta = (ClampMin = "0.0"))
	float SurfaceAcceleration = 700.0f;

	/** Acceleration away from any surface, without thrusters (cm/s²). 0 = none at all (strict). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Player", meta = (ClampMin = "0.0"))
	float FreeAcceleration = 25.0f;

	/** Distance beyond the capsule at which a surface can be touched, pushed or grabbed (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Player", meta = (ClampMin = "0.0"))
	float SurfaceReach = 45.0f;

	/** Speed of a push-off (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Player", meta = (ClampMin = "0.0"))
	float PushOffSpeed = 520.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Player", meta = (ClampMin = "0.0"))
	float PushOffCooldown = 0.35f;

	/** Braking while grabbing a surface (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Player", meta = (ClampMin = "0.0"))
	float GrabBrakeDeceleration = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Thrusters")
	bool bHasThrusters = true;

	/** Thruster acceleration (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Thrusters", meta = (ClampMin = "0.0", EditCondition = "bHasThrusters"))
	float ThrusterAcceleration = 300.0f;

	/** Seconds of thrust in a full reserve. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Thrusters", meta = (ClampMin = "0.0", EditCondition = "bHasThrusters"))
	float ThrusterCapacity = 5.0f;

	/** Reserve refilled per second while touching a surface (seconds of thrust per second). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Thrusters", meta = (ClampMin = "0.0", EditCondition = "bHasThrusters"))
	float ThrusterRefillRate = 1.0f;

	// ---- AI ----

	/** Acceleration of an AI body floating toward its path (cm/s²). Low = clumsy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|AI", meta = (ClampMin = "0.0"))
	float AIAcceleration = 200.0f;

	/** Braking of a floating AI body when it stops wanting to move (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|AI", meta = (ClampMin = "0.0"))
	float AIBrakingDeceleration = 120.0f;

	// ---- Impacts ----

	/** Share of the speed kept when bouncing off a wall (0 = stops, 1 = perfect bounce). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Impacts", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BounceRestitution = 0.3f;

	/** Below this impact speed no bounce (cm/s): the body just slides along. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Impacts", meta = (ClampMin = "0.0"))
	float BounceMinSpeed = 150.0f;

	/** From this impact speed on, OnImpact / Event.Gravity.Impact fire (cm/s). Also used for
	 *  landings after gravity came back: about 700 = a fall from 2.5 m. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Impacts", meta = (ClampMin = "0.0"))
	float HardImpactSpeed = 700.0f;

	// ---- Events ----

	/** The body's area became weightless (true) or got gravity back (false). Fires for Cling bodies too. */
	UPROPERTY(BlueprintAssignable, Category = "Zero Gravity")
	FOnZeroGravityBodyChanged OnWeightlessChanged;

	/** Hit a wall, or landed after gravity returned, at HardImpactSpeed or more. */
	UPROPERTY(BlueprintAssignable, Category = "Zero Gravity")
	FOnZeroGravityImpact OnImpact;

	// ---- Reading and actions ----

	/** True while the body's area is weightless (Cling bodies included). */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	bool IsWeightless() const { return bWeightless; }

	/** True while this component drives the body (floating). */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	bool IsFloating() const { return bDriving; }

	/** True while a surface is within reach (floating only). */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	bool IsTouchingSurface() const { return bTouchingSurface; }

	/** Thruster reserve, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	float GetThrusterPercent() const;

	/** Launches the body along Direction at Speed (replaces its velocity). Works floating or clinging. */
	UFUNCTION(BlueprintCallable, Category = "Zero Gravity")
	void PushOff(FVector Direction, float Speed);

	/** Adds Delta to the velocity while floating (recoil, explosions). False if not floating. */
	UFUNCTION(BlueprintCallable, Category = "Zero Gravity")
	bool AddFloatingVelocity(FVector Delta);

	/** Stops floating whatever the area (cutscene, scripted sequence) until called with false. */
	UFUNCTION(BlueprintCallable, Category = "Zero Gravity")
	void SetSuspended(bool bInSuspended) { bManuallySuspended = bInSuspended; }

	//~ IInputReceiverInterface
	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UCharacterMovementComponent* GetMovement() const;
	bool IsPlayerDriven() const;

	/** Another feature drives the body right now (ladder context, frozen, dead, custom mode). */
	bool IsBodyTakenByOthers() const;

	void SetWeightless(bool bNewWeightless);
	void StartFloating();
	void StopFloating(bool bLetFall);
	void FloatTick(float DeltaTime);
	void UpdateSurface();
	void ReportImpact(float Speed);

	void TryPushOff();

	void BindController(AController* Controller);

	UFUNCTION()
	void HandleControllerChanged(APawn* Pawn, AController* OldController, AController* NewController);

	UFUNCTION()
	void HandleCapsuleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UFUNCTION()
	void HandleLanded(const FHitResult& Hit);

	TWeakObjectPtr<ACharacter> Character;

	bool bWeightless = false;
	bool bDriving = false;
	bool bManuallySuspended = false;

	/** Movement settings changed while floating, given back afterwards. */
	struct FSavedMovement
	{
		float MaxFlySpeed = 0.f;
		float MaxAcceleration = 0.f;
		float BrakingDecelerationFlying = 0.f;
		float BrakingFriction = 0.f;
		bool bUseSeparateBrakingFriction = false;
	};
	FSavedMovement Saved;

	/** Last Move input (X right, Y forward) and the frame it came. */
	FVector2D MoveInput = FVector2D::ZeroVector;
	uint64 MoveInputFrame = 0;
	bool bGrabHeld = false;
	bool bThrustHeld = false;
	FInputPressFilter PushOffPress;

	bool bTouchingSurface = false;
	FVector SurfaceNormal = FVector::UpVector;

	float ThrusterReserve = 0.f;
	double LastPushOffTime = -100.0;
	double LastImpactTime = -100.0;

	/** Velocity to apply at the next tick after a bounce (the movement component recomputes the
	 *  velocity from the move at the end of its own tick, so the bounce is applied one frame later). */
	bool bHasPendingBounce = false;
	FVector PendingBounceVelocity = FVector::ZeroVector;

	/** A clinging body launched by PushOff: no weight until it hits something. */
	bool bClingLeaping = false;

	/** After gravity returns: watch the fall to report a hard landing. */
	bool bAwaitingLanding = false;
	float MaxFallSpeed = 0.f;

	TWeakObjectPtr<AController> BoundController;
};
