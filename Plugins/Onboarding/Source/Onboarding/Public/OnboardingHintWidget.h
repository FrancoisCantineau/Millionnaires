#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "OnboardingTypes.h"
#include "OnboardingHintWidget.generated.h"

class UTextBlock;

/**
 * The discreet hint line. Works as is with a Text Block named HintText; override ShowHint /
 * HideHint in Blueprint for a fade or a key icon (FOnboardingScreenHint::InputAction).
 */
UCLASS(Abstract, Blueprintable)
class ONBOARDING_API UOnboardingHintWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Onboarding")
	void ShowHint(const FOnboardingScreenHint& Hint);

	UFUNCTION(BlueprintNativeEvent, Category = "Onboarding")
	void HideHint();

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Onboarding", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HintText;
};
