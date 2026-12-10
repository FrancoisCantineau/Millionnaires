#pragma once

#include "CoreMinimal.h"
#include "PassageBase.h"
#include "LockableInterface.h"
#include "PassageHatch.generated.h"

class APassageHatch;
class UPassageHandleComponent;
class UStaticMeshComponent;

/** How a hatch can be opened from one of its sides. */
UENUM(BlueprintType)
enum class EPassageHatchAccess : uint8
{
	/** Opens and closes freely (a trapdoor, a service hatch). */
	Open,
	/** Kicked out from this side: quick, loud, and the cover is gone for good. */
	Kick,
	/** Only through its lock (an AccessControl lock: unscrew with a screwdriver, a key...) or a script. */
	Locked,
	/** Nothing to do from this side. */
	None
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnPassageHatchOpened, APassageHatch*, Hatch, AActor*, ByWho, bool, bKicked);

/**
 * A vent grille, a duct cover, a floor or ceiling hatch: the mouth of a crawl space or a service
 * shaft. The FRONT side (red arrow, +X) faces the room, the BACK side is inside the duct.
 * Typical vent grille: Front = Locked (screwed: add an AccessControl lock whose Force Tool Category
 * is Item.Tool.Screwdriver, Force Noise low), Back = Kick. From the room you need a tool and time;
 * from inside, one loud kick. Either way it stays open for good (saved): it becomes a shortcut.
 *
 * - Handles "Front" and "Back" (one per side, created here: move them to fit the mesh).
 * - Creatures: hatches sharing a VentNetwork are linked by the same ducts; an AI bridge lets
 *   creatures crawl between them and kick closed covers out (KickOpen).
 * - LinkTag: the shortcuts bridge unlocks that shortcut when it opens.
 */
UCLASS(Blueprintable)
class PASSAGES_API APassageHatch : public APassageBase, public ILockableInterface
{
	GENERATED_BODY()

public:
	APassageHatch();

	/** Opens it (ignores the lock: call it for scripted openings). */
	UFUNCTION(BlueprintCallable, Category = "Hatch")
	void Open(AActor* ByWho, bool bInstant = false);

	/** Kicks the cover out (breaks the screws). Loud. False if already open. */
	UFUNCTION(BlueprintCallable, Category = "Hatch")
	bool KickOpen(AActor* ByWho);

	/** Closes it, unless its cover was kicked out. */
	UFUNCTION(BlueprintCallable, Category = "Hatch")
	void Close();

	UFUNCTION(BlueprintPure, Category = "Hatch")
	bool IsOpen() const { return bOpen; }

	/** Where a creature stands to go in, and where it comes out (room side). */
	UFUNCTION(BlueprintPure, Category = "Hatch")
	FVector GetRoomSideLocation() const;

	UPROPERTY(BlueprintAssignable, Category = "Hatch")
	FOnPassageHatchOpened OnOpened;

	//~ APassageBase
	virtual EPassageKind GetPassageKind() const override { return EPassageKind::Hatch; }
	virtual bool IsPassable() const override { return bOpen; }
	virtual void ForceOpen(bool bInstant) override { Open(nullptr, bInstant); }
	virtual void HandleUsed(UPassageHandleComponent* Handle, AActor* User) override;
	virtual FText GetHandlePrompt(const UPassageHandleComponent* Handle) const override;

	//~ ILockableInterface
	virtual void ApplyLockState_Implementation(bool bNewLocked, AActor* LockInstigator) override;
	virtual bool IsLockEngaged_Implementation() const override { return bLocked && !bOpen; }

	// --- Components -----------------------------------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hatch")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hatch")
	TObjectPtr<UStaticMeshComponent> Frame;

	/** The grille / cover, placed closed. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hatch")
	TObjectPtr<UStaticMeshComponent> Cover;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hatch")
	TObjectPtr<UPassageHandleComponent> FrontHandle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hatch")
	TObjectPtr<UPassageHandleComponent> BackHandle;

	/** Room side spot for creatures (see VentNetwork). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hatch")
	TObjectPtr<USceneComponent> RoomSidePoint;

	// --- Settings ---------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch")
	EPassageHatchAccess FrontAccess = EPassageHatchAccess::Locked;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch")
	EPassageHatchAccess BackAccess = EPassageHatchAccess::Kick;

	/** Screwed / locked at start (a lock component on the hatch decides instead when there is one). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch")
	bool bStartLocked = true;

	/** Opens as soon as its lock opens (the grille comes off once unscrewed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch")
	bool bOpenWhenUnlocked = true;

	/** Once open, it stays open, saved (a shortcut). Off for a hatch that is opened and closed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch")
	bool bRememberOpen = true;

	/** Cover movement when open, relative to its closed placement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch")
	FVector CoverOpenOffset = FVector(10.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch")
	FRotator CoverOpenRotation = FRotator(0.f, 100.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch", meta = (ClampMin = "0.05"))
	float OpenTime = 0.5f;

	/** A kicked cover flies off (physics) instead of swinging open. Needs simple collision on its mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch")
	bool bDropCoverWhenKicked = true;

	/** Speed given to the kicked cover (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch", meta = (ClampMin = "0.0"))
	float KickImpulse = 350.f;

	/** Ducts sharing this name are connected (creatures travel between their hatches). None = not a vent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch|Creatures")
	FName VentNetwork;

	/** Creatures may come out (and go in) here. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch|Creatures")
	bool bCreaturesUse = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch|Noise", meta = (ClampMin = "0.0"))
	float KickNoiseLoudness = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch|Noise", meta = (ClampMin = "0.0"))
	float KickNoiseRange = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch|Noise", meta = (ClampMin = "0.0"))
	float OpenNoiseLoudness = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch|Noise", meta = (ClampMin = "0.0"))
	float OpenNoiseRange = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch|Sound")
	TObjectPtr<USoundBase> OpenSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch|Sound")
	TObjectPtr<USoundBase> CloseSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatch|Sound")
	TObjectPtr<USoundBase> KickSound;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FText GetDefaultPassageName() const override;

private:
	bool bOpen = false;
	bool bLocked = true;
	bool bCoverGone = false;
	float CoverAlpha = 0.f;
	float CoverTarget = 0.f;
	FTransform CoverClosedTransform;

	EPassageHatchAccess GetAccessFor(const UPassageHandleComponent* Handle) const;
	/** Another interactable component (a lock) answers while the hatch is locked. */
	bool HasLockComponent() const;
	void SetCoverAlpha(float Alpha);
	void AnimateCoverTo(float Target, bool bInstant);

	UFUNCTION()
	void HandlePassagesRestored();
};
