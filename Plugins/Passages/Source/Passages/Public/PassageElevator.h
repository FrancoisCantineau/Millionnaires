#pragma once

#include "CoreMinimal.h"
#include "PassageBase.h"
#include "PassageElevator.generated.h"

class APassageElevator;
class UAudioComponent;
class UBoxComponent;
class UCameraShakeBase;
class UPassageHandleComponent;
class UStaticMeshComponent;

/** One stop of an elevator. */
USTRUCT(BlueprintType)
struct PASSAGES_API FPassageElevatorStop
{
	GENERATED_BODY()

	/** Cabin floor height relative to the actor (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	float Height = 0.f;

	/** Shown on the buttons ("Deck 2 - Cabins"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	FText DisplayName;

	/** Landing door of this stop (any door actor: see IPassageDoorInterface). Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	TObjectPtr<AActor> LandingDoor;
};

/** What a moving cabin does when the power goes. */
UENUM(BlueprintType)
enum class EPassageElevatorPowerLoss : uint8
{
	/** Coasts to the next stop ahead and opens there (safe, nothing happens). */
	StopAtNextFloor,
	/** Stops dead between two floors until power comes back (or the player climbs out). */
	StuckBetweenFloors,
	/** Drops a short distance with a jolt, then stays stuck (horror). */
	DropThenStuck
};

UENUM(BlueprintType)
enum class EPassageElevatorState : uint8
{
	Idle,
	/** Doors closing before leaving. */
	Departing,
	Moving,
	/** Falling DropDistance after a power loss. */
	Dropping,
	Stuck
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPassageElevatorStop, APassageElevator*, Elevator, int32, StopIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPassageElevatorEvent, APassageElevator*, Elevator);

/**
 * An elevator between floors: a cabin riding in a shaft, buttons, landing doors.
 * Works for a closed service lift as well as for a glass panoramic one: build the cabin (glass,
 * frame, lights, panel) under the Cabin component, and the shaft (or an open rail along a window)
 * around it in the level. Characters standing on the cabin ride along (moving base).
 *
 * Buttons are UPassageHandleComponent boxes added in the Blueprint:
 *   "Call" + Index = landing button of stop Index (put it beside that landing door, NOT under Cabin)
 *   "Go"   + Index = cabin panel button to stop Index (under Cabin)
 *   "Next"         = single cabin button: the next stop (up, then down)
 *   "Hatch"        = emergency roof hatch (under Cabin): usable only while stuck
 * Optional shuttle mode: a pawn standing in the cabin is taken to the next stop after RideDelay.
 *
 * Power (bNeedsPower, on by default): without power calls are refused and a moving cabin reacts as
 * PowerLossBehavior says. Stuck between floors, the roof hatch opens (OnEmergencyHatchOpened: show
 * a ladder in the shaft, a crawl space...). When power returns it goes on to the nearest stop.
 * Arrivals make a little noise the AI can hear (the bell gives you away).
 * Ticks only while moving.
 */
UCLASS(Blueprintable)
class PASSAGES_API APassageElevator : public APassageBase
{
	GENERATED_BODY()

public:
	APassageElevator();

	/** Sends the cabin to StopIndex (queued if it is busy). False if refused (no power, stuck). */
	UFUNCTION(BlueprintCallable, Category = "Elevator")
	bool RequestStop(int32 StopIndex);

	UFUNCTION(BlueprintPure, Category = "Elevator")
	int32 GetCurrentStop() const { return CurrentStop; }

	UFUNCTION(BlueprintPure, Category = "Elevator")
	EPassageElevatorState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool IsMoving() const { return State == EPassageElevatorState::Moving || State == EPassageElevatorState::Dropping; }

	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool IsStuck() const { return State == EPassageElevatorState::Stuck; }

	/** Cabin floor height relative to the actor (cm). */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	float GetCabinHeight() const { return CabinHeight; }

	/** Opens the roof hatch (only while stuck, unless bForce). */
	UFUNCTION(BlueprintCallable, Category = "Elevator")
	bool OpenEmergencyHatch(AActor* ByWho, bool bForce = false);

	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool IsEmergencyHatchOpen() const { return bHatchOpen; }

	UPROPERTY(BlueprintAssignable, Category = "Elevator")
	FOnPassageElevatorStop OnArrived;

	UPROPERTY(BlueprintAssignable, Category = "Elevator")
	FOnPassageElevatorStop OnDeparted;

	/** Stopped between floors (power loss): emergency lights, alarm, jolt. */
	UPROPERTY(BlueprintAssignable, Category = "Elevator")
	FOnPassageElevatorEvent OnStuck;

	/** Moving again after being stuck. */
	UPROPERTY(BlueprintAssignable, Category = "Elevator")
	FOnPassageElevatorEvent OnUnstuck;

	UPROPERTY(BlueprintAssignable, Category = "Elevator")
	FOnPassageElevatorEvent OnEmergencyHatchOpened;

	//~ APassageBase
	virtual EPassageKind GetPassageKind() const override { return EPassageKind::Elevator; }
	virtual bool IsPassable() const override { return IsPowered() && !IsStuck(); }
	virtual void HandleUsed(UPassageHandleComponent* Handle, AActor* User) override;
	virtual FText GetHandlePrompt(const UPassageHandleComponent* Handle) const override;

	// --- Components -----------------------------------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Elevator")
	TObjectPtr<USceneComponent> Root;

	/** Everything that rides: put the cabin meshes (glass, frame), lights and buttons under it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Elevator")
	TObjectPtr<USceneComponent> Cabin;

	/** Cabin floor: characters stand on it and ride along. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Elevator")
	TObjectPtr<UStaticMeshComponent> CabinFloor;

	/** Counts the pawns inside (shuttle mode, doorway safety, camera shakes). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Elevator")
	TObjectPtr<UBoxComponent> CabinVolume;

	/** Motor hum while moving (plays TravelLoop). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Elevator")
	TObjectPtr<UAudioComponent> TravelAudio;

	// --- Settings ---------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	TArray<FPassageElevatorStop> Stops;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	int32 StartStop = 0;

	/** Cruise speed (cm/s). A panoramic glass elevator looks best slow (80 to 150). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "10.0"))
	float Speed = 200.f;

	/** Acceleration and braking (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "10.0"))
	float Acceleration = 150.f;

	/** Doors stay open this long at a stop before the cabin leaves for another call. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "0.0"))
	float DwellTime = 3.f;

	/** Time between the doors closing and the cabin starting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "0.0"))
	float DoorCloseTime = 1.2f;

	/** A pawn standing in the cabin for RideDelay is taken to the next stop (no buttons needed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	bool bShuttleMode = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "0.5", EditCondition = "bShuttleMode"))
	float RideDelay = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Power")
	EPassageElevatorPowerLoss PowerLossBehavior = EPassageElevatorPowerLoss::StuckBetweenFloors;

	/** How far the cabin falls with DropThenStuck (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Power", meta = (ClampMin = "0.0"))
	float DropDistance = 80.f;

	/** Played on the riders' cameras when the cabin jolts to a stop. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Power")
	TSubclassOf<UCameraShakeBase> StuckCameraShake;

	/** The roof hatch exists (handle "Hatch"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Power")
	bool bHasEmergencyHatch = true;

	/** Arrival bell heard by the AI (0 = silent). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Noise", meta = (ClampMin = "0.0"))
	float ArrivalNoiseLoudness = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Noise", meta = (ClampMin = "0.0"))
	float ArrivalNoiseRange = 2000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Sound")
	TObjectPtr<USoundBase> TravelLoop;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Sound")
	TObjectPtr<USoundBase> ArriveSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Sound")
	TObjectPtr<USoundBase> ButtonSound;

	/** A button pressed without power, or while stuck. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Sound")
	TObjectPtr<USoundBase> DeniedSound;

	/** Brakes screeching, cables groaning. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Sound")
	TObjectPtr<USoundBase> StuckSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Sound")
	TObjectPtr<USoundBase> HatchSound;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnPowerChanged(bool bHasPower) override;
	virtual FText GetDefaultPassageName() const override;

#if WITH_EDITOR
	virtual void OnConstruction(const FTransform& Transform) override;
#endif

private:
	EPassageElevatorState State = EPassageElevatorState::Idle;
	int32 CurrentStop = 0;
	int32 TargetStop = INDEX_NONE;
	float CabinHeight = 0.f;
	float TargetHeight = 0.f;
	float CurrentSpeed = 0.f;
	/** +1 up, -1 down: last travel direction (shuttle, resuming after a stop). */
	int32 Direction = 1;
	bool bHatchOpen = false;
	int32 PawnsInCabin = 0;
	TArray<int32> PendingStops;
	FTimerHandle DepartTimer;
	FTimerHandle DwellTimer;
	FTimerHandle RideTimer;
	FTimerHandle ResumeTimer;

	bool IsValidStop(int32 Index) const { return Stops.IsValidIndex(Index); }
	void SetCabinHeight(float Height);
	void OpenDoorsAt(int32 StopIndex);
	void CloseDoorsAt(int32 StopIndex);
	void ScheduleDeparture();
	void Depart();
	void StartTravelTo(int32 StopIndex);
	void Arrive();
	void BecomeStuck();
	void ResumeAfterPower();
	void ServeNextStop();
	void ScheduleShuttleRide();
	void ShuttleRide();
	int32 NextShuttleStop() const;
	/** First stop strictly beyond the cabin in Dir, or INDEX_NONE. */
	int32 FindStopAhead(int32 Dir) const;
	int32 FindNearestStop() const;
	void PlayShakeForRiders();
	void Deny();

	UFUNCTION()
	void OnCabinBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	UFUNCTION()
	void OnCabinEnd(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex);
};
