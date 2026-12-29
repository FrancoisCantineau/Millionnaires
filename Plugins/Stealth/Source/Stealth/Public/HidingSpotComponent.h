#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "InteractionInterface.h"
#include "HidingSpotComponent.generated.h"

class ACharacter;
class UHidingSpotComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHidingSpotUsed, UHidingSpotComponent*, Spot, bool, bEntered);

/**
 * A place to hide: a locker, the space under a bed, behind a panel. An invisible box the player uses (Interact):
 * they get in, see out through a narrow view, and get out with Interact or Jump.
 *
 * Size the box to what the player aims at, and put View (the blue diamond) where the eyes go, arrow outwards.
 * Add it to any actor (a loot locker, a bed), or place a ready-made Hiding Spot.
 */
UCLASS(ClassGroup = (Stealth), meta = (BlueprintSpawnableComponent, DisplayName = "Hiding Spot"))
class STEALTH_API UHidingSpotComponent : public UBoxComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	UHidingSpotComponent();

	/** Shown in the prompt ("Hide: locker"). Empty = just "Hide". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hiding")
	FText DisplayName;

	/** Closed on all sides: a lit lamp does not show outside. Off for the space under a bed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hiding")
	bool bHidesLight = true;

	/** Where the eyes are and look, from the component. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hiding", meta = (MakeEditWidget = true))
	FTransform View = FTransform(FVector(0.f, 0.f, 60.f));

	/** How far the player can turn their head, each way (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hiding", meta = (ClampMin = "1.0", ClampMax = "170.0"))
	float YawRange = 35.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hiding", meta = (ClampMin = "1.0", ClampMax = "85.0"))
	float PitchRange = 20.f;

	/** For the AI, getting in and out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hiding", meta = (ClampMin = "0.0"))
	float Loudness = 0.35f;

	/** The same crouched: that much quieter. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hiding", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GentleScale = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hiding|Sound")
	TObjectPtr<USoundBase> EnterSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hiding|Sound")
	TObjectPtr<USoundBase> LeaveSound;

	/** Somebody got in, or out (a door to animate). */
	UPROPERTY(BlueprintAssignable, Category = "Hiding")
	FOnHidingSpotUsed OnUsed;

	UFUNCTION(BlueprintPure, Category = "Hiding")
	ACharacter* GetOccupant() const { return Occupant.Get(); }

	UFUNCTION(BlueprintPure, Category = "Hiding")
	bool IsFree() const { return !Occupant.IsValid(); }

	/** The eyes, in the world. */
	UFUNCTION(BlueprintPure, Category = "Hiding")
	FTransform GetViewTransform() const;

	/** On the floor in front of it: where somebody searching it stands. */
	UFUNCTION(BlueprintPure, Category = "Hiding")
	FVector GetFrontLocation(float Distance = 110.f) const;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

	// ---- For UStealthComponent ----

	void SetOccupant(ACharacter* NewOccupant) { Occupant = NewOccupant; }
	void NotifyUsed(bool bEntered);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	TWeakObjectPtr<ACharacter> Occupant;
};
