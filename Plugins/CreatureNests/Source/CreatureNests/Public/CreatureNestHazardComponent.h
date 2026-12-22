#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "GameplayTagContainer.h"
#include "CreatureNestHazardComponent.generated.h"

/**
 * Put it on anything that should hurt nests nearby: a lit flare (Light), a burning fuel puddle or
 * an incendiary grenade (Fire), a demolition charge (Explosion, Burst). Damage over time while
 * active, and/or a one-shot Burst. Works with nest actors of loaded levels.
 */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class CREATURENESTS_API UCreatureNestHazardComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UCreatureNestHazardComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard", meta = (Categories = "Nest.Damage"))
	FGameplayTag DamageKind;

	/** Damage per second to nests in range while active (0 = only bursts). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard", meta = (ClampMin = "0.0"))
	float DamagePerSecond = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard", meta = (ClampMin = "0.0"))
	float Radius = 300.f;

	/** Walls protect nests. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard")
	bool bNeedSight = false;

	/** Starts active. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard")
	bool bStartActive = true;

	/** Turns itself off after this many seconds (flare burning out). Negative = never. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard")
	float ActiveSeconds = -1.f;

	UFUNCTION(BlueprintCallable, Category = "Hazard")
	void SetHazardActive(bool bActive);

	UFUNCTION(BlueprintPure, Category = "Hazard")
	bool IsHazardActive() const { return bHazardActive; }

	/** One-shot damage (a charge going off). Radius < 0 = the component's radius. Returns nests hit. */
	UFUNCTION(BlueprintCallable, Category = "Hazard")
	int32 Burst(float Amount, float BurstRadius = -1.f);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	bool bHazardActive = false;
	float ActiveTimeLeft = -1.f;
};
