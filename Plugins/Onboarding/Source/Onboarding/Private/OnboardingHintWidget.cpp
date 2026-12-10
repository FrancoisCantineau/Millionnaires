#include "OnboardingHintWidget.h"

#include "Components/TextBlock.h"

void UOnboardingHintWidget::ShowHint_Implementation(const FOnboardingScreenHint& Hint)
{
	if (HintText)
	{
		HintText->SetText(Hint.Text);
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UOnboardingHintWidget::HideHint_Implementation()
{
	SetVisibility(ESlateVisibility::Collapsed);
}
