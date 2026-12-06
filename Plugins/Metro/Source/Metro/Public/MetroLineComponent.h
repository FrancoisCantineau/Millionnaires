// MetroLineComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "MetroLineComponent.generated.h"

class USplineFollowerComponent;
class UMetroLineComponent;
class AMetroStation;

USTRUCT(BlueprintType)
struct FMetroArrivalInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<USplineFollowerComponent> Train;

	/** Estimated seconds until this train's doors open at the queried station. Approximate —
	 *  assumes cruise speed for travel time and does not model accel/brake ramp precisely,
	 *  which is fine for a UI countdown. */
	UPROPERTY(BlueprintReadOnly)
	float EstimatedSeconds = 0.f;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMetroLineLifecycle, UMetroLineComponent* /*Line*/);

/**
 * Placed on the same Actor as a metro line's spline (the "SplineOwner" trains reference).
 * Keeps a registry of all trains currently running the line and answers arrival-ETA queries
 * for station display panels.
 *
 * The line knows nothing about why it would stop. Anything (a power-cut bridge, a quest, a
 * Blueprint) can hold it with SetLineHeld(true): held trains finish their current approach
 * normally, or brake where they are mid-track, then wait with doors open until released.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class METRO_API UMetroLineComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetroLineComponent();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	/** Called by each SplineFollowerComponent on this line during its own BeginPlay/EndPlay. */
	void RegisterTrain(USplineFollowerComponent* Train);
	void UnregisterTrain(USplineFollowerComponent* Train);

	/** Up to MaxCount upcoming arrivals at Station across all registered trains, soonest first. */
	UFUNCTION(BlueprintCallable, Category = "MetroLine")
	TArray<FMetroArrivalInfo> GetNextArrivals(AMetroStation* Station, int32 MaxCount = 2) const;

	/** Holds (or releases) every train of this line. Trains that register later inherit the hold. */
	UFUNCTION(BlueprintCallable, Category = "MetroLine")
	void SetLineHeld(bool bHeld);

	UFUNCTION(BlueprintPure, Category = "MetroLine")
	bool IsLineHeld() const { return bLineHeld; }

	/** Free tag identifying this line for other systems (e.g. the zone a power-cut bridge matches). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MetroLine")
	FGameplayTag ZoneType;

	/** Native hooks for bridge plugins: fired when any line begins / ends play. */
	static FOnMetroLineLifecycle OnLineBeginPlay;
	static FOnMetroLineLifecycle OnLineEndPlay;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<USplineFollowerComponent>> RegisteredTrains;

	bool bLineHeld = false;
};
