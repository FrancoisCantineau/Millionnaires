#pragma once

#include "CoreMinimal.h"
#include "PassageBase.h"
#include "LockableInterface.h"
#include "PassageChute.generated.h"

class ACharacter;
class UAudioComponent;
class UCameraShakeBase;
class UPassageHandleComponent;
class USplineComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPassageChuteRide, APassageChute*, Chute, ACharacter*, Rider);

/**
 * A one-way chute (rubbish chute, laundry chute, cargo slide): the player opens the hatch, drops
 * in and slides down the Path spline to its end, several floors below, then tumbles out loudly.
 * Fast, risky, no way back up: a way to flee, or a shortcut from the top of a section to its
 * bottom. The player can look around during the slide but not steer.
 *
 * - Path: draw the spline from the hatch to the exit; it is the path of the body's centre, so keep
 *   it a capsule half-height above the chute's floor. Its end tangent gives the exit direction.
 * - The slide speeds up on steep parts (gravity) between MinSpeed and MaxSpeed.
 * - Lockable (ILockableInterface): add an AccessControl lock to need a key or a tool first.
 * - OnRideFinished: apply fall damage, play a landing, spill rubbish... in Blueprint.
 */
UCLASS(Blueprintable)
class PASSAGES_API APassageChute : public APassageBase, public ILockableInterface
{
	GENERATED_BODY()

public:
	APassageChute();

	/** Sends Rider down the chute. False if locked, busy or not a character. */
	UFUNCTION(BlueprintCallable, Category = "Chute")
	bool StartRide(ACharacter* Rider);

	UFUNCTION(BlueprintPure, Category = "Chute")
	bool IsBusy() const { return CurrentRider.IsValid(); }

	UPROPERTY(BlueprintAssignable, Category = "Chute")
	FOnPassageChuteRide OnRideStarted;

	UPROPERTY(BlueprintAssignable, Category = "Chute")
	FOnPassageChuteRide OnRideFinished;

	//~ APassageBase
	virtual EPassageKind GetPassageKind() const override { return EPassageKind::Chute; }
	virtual bool IsPassable() const override { return !bLocked; }
	virtual void ForceOpen(bool bInstant) override;
	virtual void HandleUsed(UPassageHandleComponent* Handle, AActor* User) override;
	virtual FText GetHandlePrompt(const UPassageHandleComponent* Handle) const override;

	//~ ILockableInterface
	virtual void ApplyLockState_Implementation(bool bNewLocked, AActor* LockInstigator) override;
	virtual bool IsLockEngaged_Implementation() const override { return bLocked; }

	// --- Components -----------------------------------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chute")
	TObjectPtr<USceneComponent> Root;

	/** The hatch the player opens to drop in. Rotated by HatchOpenRotation while someone goes in. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chute")
	TObjectPtr<UStaticMeshComponent> Hatch;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chute")
	TObjectPtr<UPassageHandleComponent> EntryHandle;

	/** Path of the rider's centre, from the hatch to the exit. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chute")
	TObjectPtr<USplineComponent> Path;

	/** Rattle of the slide, follows the rider. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chute")
	TObjectPtr<UAudioComponent> SlideAudio;

	// --- Settings ---------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute")
	bool bStartLocked = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute")
	FRotator HatchOpenRotation = FRotator(70.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute", meta = (ClampMin = "0.0"))
	float StartSpeed = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute", meta = (ClampMin = "10.0"))
	float MinSpeed = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute", meta = (ClampMin = "10.0"))
	float MaxSpeed = 1200.f;

	/** Acceleration on a vertical drop (cm/s²); scaled by the slope. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute", meta = (ClampMin = "0.0"))
	float Gravity = 980.f;

	/** Constant braking (cm/s²): friction of the chute. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute", meta = (ClampMin = "0.0"))
	float Friction = 200.f;

	/** Part of the slide speed kept when the rider is thrown out (0 = drops straight down). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ExitSpeedScale = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute")
	TSubclassOf<UCameraShakeBase> RideCameraShake;

	/** The landing, heard by the AI. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute|Noise", meta = (ClampMin = "0.0"))
	float LandingNoiseLoudness = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute|Noise", meta = (ClampMin = "0.0"))
	float LandingNoiseRange = 2500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute|Sound")
	TObjectPtr<USoundBase> HatchSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute|Sound")
	TObjectPtr<USoundBase> SlideLoop;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute|Sound")
	TObjectPtr<USoundBase> LandingSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chute|Sound")
	TObjectPtr<USoundBase> DeniedSound;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FText GetDefaultPassageName() const override;

private:
	bool bLocked = false;
	TWeakObjectPtr<ACharacter> CurrentRider;
	float Distance = 0.f;
	float RideSpeed = 0.f;
	FRotator HatchClosedRotation = FRotator::ZeroRotator;
	FTimerHandle HatchTimer;

	void FinishRide(bool bReachedEnd);
	void CloseHatch();
};
