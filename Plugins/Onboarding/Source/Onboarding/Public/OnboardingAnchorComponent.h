#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "OnboardingAnchorComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOnboardingHighlightChanged, bool, bHighlighted);

/**
 * Something a hint can point at without any arrow on screen: the console that rings, the locker,
 * the map screen. Highlighted = the owner's components tagged HighlightComponentTag blink (a lamp,
 * an emissive mesh, a light), plus OnHighlightChanged for anything else (a sound, a material).
 */
UCLASS(ClassGroup = (Onboarding), meta = (BlueprintSpawnableComponent))
class ONBOARDING_API UOnboardingAnchorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UOnboardingAnchorComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Onboarding", meta = (Categories = "Onboarding.Anchor"))
	FGameplayTag AnchorTag;

	/** Components of the owner with this component tag are shown while highlighted (and blink). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Onboarding")
	FName HighlightComponentTag = TEXT("OnboardingHighlight");

	/** Seconds for one on/off cycle. 0 = steady. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Onboarding", meta = (ClampMin = "0.0", Units = "s"))
	float BlinkPeriod = 1.2f;

	UPROPERTY(BlueprintAssignable, Category = "Onboarding")
	FOnOnboardingHighlightChanged OnHighlightChanged;

	UFUNCTION(BlueprintCallable, Category = "Onboarding")
	void SetHighlighted(bool bOn);

	UFUNCTION(BlueprintPure, Category = "Onboarding")
	bool IsHighlighted() const { return bHighlighted; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Blink();
	void SetTaggedVisible(bool bVisible);

	bool bHighlighted = false;
	bool bBlinkOn = false;
	FTimerHandle BlinkTimer;
};
