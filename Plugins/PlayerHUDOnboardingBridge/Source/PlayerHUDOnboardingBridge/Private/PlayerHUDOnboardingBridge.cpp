#include "PlayerHUDOnboardingBridge.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "OnboardingPlayerComponent.h"
#include "OnboardingSettings.h"
#include "OnboardingSubsystem.h"
#include "PlayerHUDSubsystem.h"

void UPlayerHUDOnboardingBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(this))
	{
		Onboarding->SetScreenHintsDrawnElsewhere(true);
	}
}

void UPlayerHUDOnboardingBridge::Deinitialize()
{
	if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(this))
	{
		Onboarding->SetScreenHintsDrawnElsewhere(false);
	}
	Super::Deinitialize();
}

void UPlayerHUDOnboardingBridge::GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn)
{
	const UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(&Pawn);
	FOnboardingScreenHint Hint;
	if (!Onboarding || !GetDefault<UOnboardingSettings>()->HintWidgetClass.IsNull() || !Onboarding->GetScreenHint(Hint))
	{
		return;
	}
	if (const UOnboardingPlayerComponent* Component = Pawn.FindComponentByClass<UOnboardingPlayerComponent>(); Component && Component->HintWidgetClass)
	{
		return; // this body draws them itself
	}
	FHUDNotice Notice;
	Notice.Id = TEXT("OnboardingHint");
	Notice.Text = Hint.Text;
	// Renewed as long as the hint is there; it fades by itself once the lesson is learned.
	HUD.ShowNotice(Notice, 0.5f);
}
