#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TensionFeedbackComponent.generated.h"

class UPostProcessComponent;

/**
 * Lets the player FEEL the tension on screen, subtly: the edges darken, grain and colour fringes
 * creep in, colours drain. Add it to the player pawn in Blueprint. It creates its own unbound
 * post process (it does not touch the level's post process volumes) and follows the smoothed
 * tension of UTensionSubsystem.
 *
 * Keep it subtle: at full tension the player must still see. The values below are the ones at
 * tension 1, reached by blending (weight = tension, shaped by TensionExponent: > 1 = only the high tension shows).
 */
UCLASS(ClassGroup = (Atmosphere), meta = (BlueprintSpawnableComponent))
class ATMOSPHERE_API UTensionFeedbackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTensionFeedbackComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Feedback", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float MaxVignette = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Feedback", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MaxFilmGrain = 0.35f;

	/** Chromatic aberration. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Feedback", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float MaxFringe = 1.2f;

	/** Colour saturation at full tension (1 = unchanged). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Feedback", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SaturationAtMax = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Feedback", meta = (ClampMin = "0.5", ClampMax = "4.0"))
	float TensionExponent = 1.6f;

	/** Below this smoothed tension nothing is applied. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Feedback", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DeadZone = 0.1f;

	/** Post process priority (above the level volumes). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Feedback")
	float Priority = 10.f;

	/** Global multiplier (accessibility option: 0 = off). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Feedback", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Strength = 1.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UPostProcessComponent> PostProcess;

	float AppliedAlpha = -1.f;
};
