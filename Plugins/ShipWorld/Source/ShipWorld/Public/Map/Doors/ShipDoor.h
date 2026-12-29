#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Map/Events/IncidentManager.h"
#include "LockableInterface.h"
#include "ShipDoor.generated.h"

class APawn;
class AShipDoor;
class UBoxComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UAnimSequenceBase;
class USoundBase;

UENUM(BlueprintType)
enum class EShipDoorPowerCut : uint8
{
	/** Freezes where it is: an open door stays open, a closed door stays shut. */
	Freeze,
	/** Slams shut and stays shut until power comes back. */
	ForceClose,
	/** Opens and stays open (fail-safe door). */
	ForceOpen,
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShipDoorEvent, AShipDoor*, Door);

/**
 * Sliding ship door. Two ways to animate it:
 * - an animated skeletal mesh (DoorMesh + OpenAnimation, e.g. Galaxy SK_Door_A), or
 * - a static leaf (Leaf, e.g. Galaxy SM_Door_B_Static) sliding by LeafOpenOffset.
 * Opens when a pawn enters Trigger, closes CloseDelay seconds after the last one left.
 * A power cut (Incident.AffectsSystem.Door on its Zone / Floor) locks it (see PowerCutBehavior).
 * An elevator drives its landing doors with Open / Close and bAutoOpen = false.
 * It is heard (AI hearing). Pushed by somebody crouched, it slides slowly and almost without a noise.
 * Ticks only while a static leaf slides; otherwise overlaps and timers.
 * Lockable (ILockableInterface): a key reader / keypad component on the door (AccessControl)
 * locks and unlocks it; while locked, the player interacts with that component.
 */
UCLASS(Blueprintable)
class SHIPWORLD_API AShipDoor : public AActor, public ILockableInterface
{
	GENERATED_BODY()

public:
	AShipDoor();

	UFUNCTION(BlueprintCallable, Category = "Door")
	void Open();

	UFUNCTION(BlueprintCallable, Category = "Door")
	void Close();

	/** A locked door ignores pawns; Open / Close calls from code still work unless powered off. */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void SetLocked(bool bNewLocked);

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsLocked() const { return bLocked; }

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsOpen() const { return bWantsOpen; }

	//~ ILockableInterface
	virtual void ApplyLockState_Implementation(bool bNewLocked, AActor* LockInstigator) override { SetLocked(bNewLocked); }
	virtual bool IsLockEngaged_Implementation() const override { return bLocked; }

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsPowered() const { return !bPowerCut; }

	/** A pawn stepped into the trigger (also fired when locked or unpowered). */
	UPROPERTY(BlueprintAssignable, Category = "Door")
	FOnShipDoorEvent OnPawnApproach;

	UPROPERTY(BlueprintAssignable, Category = "Door")
	FOnShipDoorEvent OnOpened;

	UPROPERTY(BlueprintAssignable, Category = "Door")
	FOnShipDoorEvent OnClosed;

	// --- Components ---------------------------------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<USkeletalMeshComponent> DoorMesh;

	/** Static door leaf, slid by LeafOpenOffset when there is no OpenAnimation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<UStaticMeshComponent> Leaf;

	/** Pawns inside open the door. Size it to the corridor in front of and behind the door. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<UBoxComponent> Trigger;

	/** Blocks pawns and traces while the door is shut (the skeletal mesh has no collision). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<UBoxComponent> Blocker;

	// --- Settings ----------------------------------------------------------------------

	/** Animation that opens the door (Galaxy: A_Door_A_Anim). Closing plays it backwards. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	TObjectPtr<UAnimSequenceBase> OpenAnimation;

	/** Time in OpenAnimation where the door is fully open. <= 0 = end of the animation.
	 *  Use the middle of the animation if it opens then closes in one go. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float OpenedTime = -1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door", meta = (ClampMin = "0.1"))
	float PlayRate = 1.f;

	/** Leaf displacement when fully open (relative to its closed position). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	FVector LeafOpenOffset = FVector(0.f, 190.f, 0.f);

	/** Seconds for the leaf to slide fully open or shut. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door", meta = (ClampMin = "0.05"))
	float SlideDuration = 0.7f;

	/** Opens for pawns entering Trigger. Off for elevator landing doors. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	bool bAutoOpen = true;

	/** Only player-controlled pawns open it (crew and creatures do not). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	bool bOnlyPlayers = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door", meta = (ClampMin = "0.0"))
	float CloseDelay = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	bool bStartLocked = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	bool bStartOpen = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Sound")
	TObjectPtr<USoundBase> OpenSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Sound")
	TObjectPtr<USoundBase> CloseSound;

	/** Played when a pawn arrives at a locked or unpowered door. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Sound")
	TObjectPtr<USoundBase> DeniedSound;

	/** How far the AI hears it open or shut (1 = the full hearing range of whoever listens). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Noise", meta = (ClampMin = "0.0"))
	float NoiseLoudness = 0.55f;

	/** The same, when the last pawn at the door is crouched. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Noise", meta = (ClampMin = "0.0"))
	float GentleNoiseLoudness = 0.12f;

	/** Speed of the door eased by somebody crouched. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Noise", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float GentleSpeed = 0.4f;

	/** Power zone. Hierarchical: a cut on Zone.Quarter also reaches Zone.Quarter.Deck2. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Power")
	FGameplayTag ZoneType;

	/** Deck index for cuts limited to one floor. -1 = any. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Power")
	int32 Floor = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Power")
	EShipDoorPowerCut PowerCutBehavior = EShipDoorPowerCut::Freeze;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool bWantsOpen = false;
	bool bLocked = false;
	bool bPowerCut = false;
	/** The current move is eased by hand. */
	bool bGentle = false;
	int32 PawnsInside = 0;
	/** The last pawn that came to the door or left it: its noise. */
	TWeakObjectPtr<APawn> LastPawn;
	bool bLastPawnCrouched = false;
	FTimerHandle CloseTimer;
	FTimerHandle BlockerTimer;

	FVector LeafClosedLocation = FVector::ZeroVector;
	/** 0 = shut, 1 = open. */
	float LeafAlpha = 0.f;

	bool UsesLeaf() const;
	float GetOpenedTime() const;
	void PlayTo(bool bOpen, bool bInstant);
	bool CountsAsOpener(AActor* Actor) const;
	void NotePawn(AActor* Actor);
	void RefreshFromPawns();
	void ApplyPowerState(bool bNewPowerCut);
	bool IsAffectedByActiveIncident() const;

	UFUNCTION()
	void OnTriggerBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	UFUNCTION()
	void OnTriggerEnd(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex);

	UFUNCTION()
	void OnIncidentTriggered(FShipIncident Incident);

	UFUNCTION()
	void OnIncidentResolved(FShipIncident Incident);
};
