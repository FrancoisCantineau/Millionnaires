#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "NeedHealthEffectComponent.generated.h"

/** Health change while a need is in a stage. */
USTRUCT(BlueprintType)
struct NEEDSCOMBAT_API FNeedHealthEffect
{
	GENERATED_BODY()

	/** Stage (or parent of stages) that triggers the effect: Need.Hunger.Starving. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Needs")
	FGameplayTag StageTag;

	/** Health per game hour while in the stage: negative hurts, positive heals. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Needs")
	float HealthPerGameHour = -20.f;

	/** Never brings health below this percentage (0 = the need can kill). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Needs", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float MinHealthPercent = 0.f;
};

/**
 * Applies health effects of the owner's needs (every UNeedComponent on the same actor).
 * Default: starving costs 20 health per game hour (about 6 real minutes from full to dead
 * with the default 30-minute day). Add it to the character next to the needs.
 */
UCLASS(ClassGroup = (Needs), meta = (BlueprintSpawnableComponent, DisplayName = "Need Health Effects"))
class NEEDSCOMBAT_API UNeedHealthEffectComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeedHealthEffectComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Needs")
	TArray<FNeedHealthEffect> Effects;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	double LastGameTime = -1.0;
};
