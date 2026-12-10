#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "RemoteRelayComponent.generated.h"

/**
 * Radio relay (antenna, repeater box): machines near it keep their signal even far from the
 * port. Place it on any actor. Signal = best of the port and every powered relay.
 */
UCLASS(ClassGroup = (RemoteOperation), meta = (BlueprintSpawnableComponent))
class REMOTEOPERATION_API URemoteRelayComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Multiplies the machine's radio range from this relay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Remote Relay", meta = (ClampMin = "0"))
	float RangeMultiplier = 0.8f;

	/** Off: does not relay (power cut, broken antenna). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Remote Relay")
	bool bPowered = true;

	UFUNCTION(BlueprintCallable, Category = "Remote Relay")
	void SetPowered(bool bInPowered) { bPowered = bInPowered; }
};
