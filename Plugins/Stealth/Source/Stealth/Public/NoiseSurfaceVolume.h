#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NoiseSurfaceVolume.generated.h"

class UBoxComponent;

/**
 * A floor that changes how loud steps are: grating and broken glass give the player away, a carpet or
 * moss covers them. Put the box around the floor. No collision, no overlap events.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Noise Surface Volume"))
class STEALTH_API ANoiseSurfaceVolume : public AActor
{
	GENERATED_BODY()

public:
	ANoiseSurfaceVolume();

	/** Steps and landings are this much louder (above 1) or quieter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Noise", meta = (ClampMin = "0.0"))
	float StepScale = 1.8f;

	UFUNCTION(BlueprintPure, Category = "Noise")
	bool ContainsLocation(const FVector& WorldLocation) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Noise")
	TObjectPtr<UBoxComponent> Box;
};
