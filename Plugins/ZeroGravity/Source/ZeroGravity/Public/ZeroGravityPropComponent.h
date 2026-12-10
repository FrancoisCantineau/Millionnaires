#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ZeroGravityPropComponent.generated.h"

class UPrimitiveComponent;

/**
 * Lets a prop that normally sits still (chair, cup, crate, papers, a pickup) lift off when its
 * area loses gravity. Add it to the prop's Blueprint or to a placed actor.
 *
 * When the zero gravity volume around it becomes weightless, its mesh starts simulating physics
 * (it must be Movable, with simple collision) and drifts with the other objects; it falls where
 * it is when gravity returns and stays a physics object afterwards.
 * Objects that already simulate physics need nothing: the volume takes them anyway.
 */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent, DisplayName = "Zero Gravity Prop"))
class ZEROGRAVITY_API UZeroGravityPropComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UZeroGravityPropComponent();

	/** Component name of the mesh to release. None = the actor's root if it is a primitive, else its first static mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity")
	FName MeshComponentName;

	/** Chance (0..1) that this prop lifts off at all: some stay put, which looks less mechanical. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LiftOffChance = 1.0f;

	/** The mesh this component releases, or null. */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	UPrimitiveComponent* GetPropMesh() const;

	/** Turns physics on for the mesh. False if it cannot (not Movable, no mesh) or stayed put. */
	UFUNCTION(BlueprintCallable, Category = "Zero Gravity")
	bool Release();

	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	bool IsReleased() const { return bReleased; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool bReleased = false;
	bool bTried = false;
};
