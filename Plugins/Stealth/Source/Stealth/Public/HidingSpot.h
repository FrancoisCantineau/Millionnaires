#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HidingSpot.generated.h"

class UHidingSpotComponent;
class UStaticMeshComponent;

/**
 * A ready-made hiding spot: a body, a door that swings when somebody gets in or out, and the spot itself.
 * Choose the meshes. Without a door mesh it is the space under a bed or a table: untick Hides Light on the
 * Spot and lower its View.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Hiding Spot"))
class STEALTH_API AHidingSpot : public AActor
{
	GENERATED_BODY()

public:
	AHidingSpot();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hiding")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Turns around its own pivot: put the pivot on the hinges. Place it shut. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hiding")
	TObjectPtr<UStaticMeshComponent> Door;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hiding")
	TObjectPtr<UHidingSpotComponent> Spot;

	/** How far the door swings while somebody gets through. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hiding")
	FRotator DoorRotation = FRotator(0.f, -95.f, 0.f);

	/** Seconds to open and shut again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hiding", meta = (ClampMin = "0.1", Units = "s"))
	float DoorSeconds = 0.9f;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleUsed(UHidingSpotComponent* UsedSpot, bool bEntered);

	FQuat DoorShut = FQuat::Identity;
	float DoorTime = 0.f;
};
