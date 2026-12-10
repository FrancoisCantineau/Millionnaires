#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "SpiderLegsComponent.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSpiderFootDown, FVector, FootLocation);

/**
 * Procedural spider legs made of simple meshes (two segments per leg), for a crawler without a
 * skeletal mesh. Attach it to the body: its up axis is the body's up. Every leg keeps its foot
 * planted on the surface under its rest point and steps (arc, short duration) when the body has
 * moved too far; a leg never steps while a neighbour is in the air, which gives an alternating
 * gait. Knees bend up and outwards (two-bone IK). Works on walls and ceilings since everything is
 * in the body's frame.
 *
 * Replace it later with a skeletal mesh and its own IK: nothing else depends on it.
 */
UCLASS(ClassGroup = (Rendering), meta = (BlueprintSpawnableComponent))
class SURFACECRAWLER_API USpiderLegsComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	USpiderLegsComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Legs per side (3 = six legs, 4 = eight). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs", meta = (ClampMin = "1", ClampMax = "6"))
	int32 LegsPerSide = 3;

	/** Distance from the centre to the hips (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs", meta = (ClampMin = "0"))
	float HipRadius = 6.0f;

	/** Distance from the centre to where a foot rests (cm, on the surface plane). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs", meta = (ClampMin = "1"))
	float FootReach = 20.0f;

	/** Spread of the legs from front to back (degrees, total). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs", meta = (ClampMin = "10", ClampMax = "170"))
	float LegSpread = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs", meta = (ClampMin = "1"))
	float UpperLength = 13.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs", meta = (ClampMin = "1"))
	float LowerLength = 17.0f;

	/** Leg thickness (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs", meta = (ClampMin = "0.1"))
	float Thickness = 1.4f;

	/** How far below the hips the surface is looked for (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs", meta = (ClampMin = "1"))
	float TraceDepth = 35.0f;

	/** A foot steps when its rest point is further than this (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs", meta = (ClampMin = "1"))
	float StepThreshold = 9.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs", meta = (ClampMin = "0.02"))
	float StepDuration = 0.11f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs", meta = (ClampMin = "0"))
	float StepHeight = 5.0f;

	/** Mesh of one segment, stretched along its Z axis (default: engine cylinder, 100 units tall). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs")
	TObjectPtr<UStaticMesh> SegmentMesh;

	/** Height of SegmentMesh along Z, in its own units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs", meta = (ClampMin = "1"))
	float SegmentMeshHeight = 100.0f;

	/** Width of SegmentMesh, in its own units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs", meta = (ClampMin = "1"))
	float SegmentMeshWidth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spider Legs")
	TObjectPtr<UMaterialInterface> SegmentMaterial;

	/** Freezes the legs where they are (dead or switched-off machine). */
	UFUNCTION(BlueprintCallable, Category = "Spider Legs")
	void SetLegsFrozen(bool bFrozen) { bLegsFrozen = bFrozen; }

	/** Fired when a foot touches down (footstep sounds: location = the foot). */
	UPROPERTY(BlueprintAssignable, Category = "Spider Legs")
	FOnSpiderFootDown OnFootDown;

private:
	struct FLeg
	{
		FVector HipLocal = FVector::ZeroVector;
		FVector RestLocal = FVector::ZeroVector;
		FVector Foot = FVector::ZeroVector;
		FVector StepFrom = FVector::ZeroVector;
		FVector StepTo = FVector::ZeroVector;
		float StepAlpha = -1.0f;
		bool bInitialised = false;
		UStaticMeshComponent* Upper = nullptr;
		UStaticMeshComponent* Lower = nullptr;
	};

	void BuildLegs();
	FVector FindFootTarget(const FTransform& Body, const FLeg& Leg) const;
	bool CanStep(int32 Index) const;
	void PlaceSegment(UStaticMeshComponent* Segment, const FVector& From, const FVector& To) const;

	TArray<FLeg> Legs;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> SegmentComponents;

	bool bLegsFrozen = false;
};
