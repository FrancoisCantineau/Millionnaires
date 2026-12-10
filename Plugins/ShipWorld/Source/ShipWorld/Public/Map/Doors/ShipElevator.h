#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Map/Events/IncidentManager.h"
#include "ShipElevator.generated.h"

class AShipDoor;
class AShipElevator;
class UBoxComponent;
class UStaticMeshComponent;
class USoundBase;
class UAudioComponent;

/** One stop of an elevator. */
USTRUCT(BlueprintType)
struct SHIPWORLD_API FShipElevatorStop
{
	GENERATED_BODY()

	/** Cabin floor height relative to the actor (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	float Height = 0.f;

	/** Name shown by panels ("Pont 2 - Cabines"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	FText DisplayName;

	/** Shaft door of this landing (an AShipDoor with bAutoOpen off). A pawn approaching it calls the cabin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	TObjectPtr<AShipDoor> LandingDoor;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnElevatorStop, AShipElevator*, Elevator, int32, StopIndex);

/**
 * Elevator: a cabin moving between stops in a shaft, with landing doors.
 * For new elevators prefer APassageElevator (Passages plugin): buttons, glass cabins, stuck between
 * floors on a power loss, emergency hatch. This one is kept for the levels that already use it.
 * - A pawn approaching a landing door calls the cabin there.
 * - GoToStop (Blueprint, panels) sends it anywhere.
 * - Optional shuttle mode: a pawn standing in the cabin is taken to the next stop after RideDelay.
 * - A power cut on its Zone / Floor stops it at the next stop with the doors open, until restored
 *   (the stairs become the only way).
 * Ticks only while moving.
 */
UCLASS(Blueprintable)
class SHIPWORLD_API AShipElevator : public AActor
{
	GENERATED_BODY()

public:
	AShipElevator();

	UFUNCTION(BlueprintCallable, Category = "Elevator")
	void GoToStop(int32 StopIndex);

	UFUNCTION(BlueprintPure, Category = "Elevator")
	int32 GetCurrentStop() const { return CurrentStop; }

	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool IsMoving() const { return bMoving; }

	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool IsPowered() const { return !bPowerCut; }

	UPROPERTY(BlueprintAssignable, Category = "Elevator")
	FOnElevatorStop OnArrived;

	UPROPERTY(BlueprintAssignable, Category = "Elevator")
	FOnElevatorStop OnDeparted;

	// --- Components -----------------------------------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Elevator")
	TObjectPtr<USceneComponent> Root;

	/** Everything that rides: put the cabin meshes, lights and panels under it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Elevator")
	TObjectPtr<USceneComponent> Cabin;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Elevator")
	TObjectPtr<UStaticMeshComponent> CabinMesh;

	/** Pawns inside ride along (shuttle mode, and departure waits while one is in the doorway). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Elevator")
	TObjectPtr<UBoxComponent> CabinVolume;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Elevator")
	TObjectPtr<UAudioComponent> TravelAudio;

	// --- Settings ---------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	TArray<FShipElevatorStop> Stops;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	int32 StartStop = 0;

	/** Cruise speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "10.0"))
	float Speed = 220.f;

	/** Doors open time at a stop before the cabin may leave for a call elsewhere. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "0.0"))
	float DwellTime = 3.f;

	/** Time between the doors closing and the cabin starting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "0.0"))
	float DoorCloseTime = 1.2f;

	/** A pawn standing in the cabin for RideDelay is taken to the next stop (up, then down). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator")
	bool bShuttleMode = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator", meta = (ClampMin = "0.5", EditCondition = "bShuttleMode"))
	float RideDelay = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Sound")
	TObjectPtr<USoundBase> TravelLoop;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Sound")
	TObjectPtr<USoundBase> ArriveSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Power")
	FGameplayTag ZoneType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elevator|Power")
	int32 Floor = -1;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

#if WITH_EDITOR
	virtual void OnConstruction(const FTransform& Transform) override;
#endif

private:
	int32 CurrentStop = 0;
	int32 TargetStop = INDEX_NONE;
	int32 Direction = 1;
	bool bMoving = false;
	bool bPowerCut = false;
	int32 PawnsInCabin = 0;
	float TravelFrom = 0.f;
	float TravelTo = 0.f;
	float TravelAlpha = 0.f;
	TArray<int32> PendingCalls;
	FTimerHandle DepartTimer;
	FTimerHandle RideTimer;
	FTimerHandle DwellTimer;

	bool IsValidStop(int32 Index) const { return Stops.IsValidIndex(Index); }
	void SetCabinHeight(float Height);
	void OpenDoorsAt(int32 StopIndex);
	void CloseDoorsAt(int32 StopIndex);
	void RequestStop(int32 StopIndex);
	void ServeNextCall();
	void StartTravel();
	void Arrive();
	void ScheduleRide();
	int32 NextShuttleStop();
	bool IsAffectedByActiveIncident() const;
	void ApplyPowerState(bool bNewPowerCut);

	UFUNCTION()
	void OnLandingApproach(AShipDoor* Door);

	UFUNCTION()
	void OnCabinBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	UFUNCTION()
	void OnCabinEnd(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex);

	UFUNCTION()
	void OnIncidentTriggered(FShipIncident Incident);

	UFUNCTION()
	void OnIncidentResolved(FShipIncident Incident);
};
