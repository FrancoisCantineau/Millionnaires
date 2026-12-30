#include "PlayerHUDOnboardingBridge.h"

#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "NativeGameplayTags.h"
#include "OnboardingPlayerComponent.h"
#include "OnboardingSettings.h"
#include "OnboardingSubsystem.h"
#include "PlayerHUDSubsystem.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlayerHUDOnboarding_Event_Checked, "Event.PlayerHUD.Checked");

void UPlayerHUDOnboardingBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(this))
	{
		Onboarding->SetScreenHintsDrawnElsewhere(true);
		TWeakObjectPtr<UPlayerHUDSubsystem> WeakHUD = UPlayerHUDSubsystem::Get(this);
		Onboarding->RegisterTextToken(this, TEXT("HudKey"), [WeakHUD]() { return WeakHUD.IsValid() ? WeakHUD->GetCheckKeyText() : FText::GetEmpty(); });
		Onboarding->SetKeyNamer(this, [WeakHUD](const UInputAction* Action) { return WeakHUD.IsValid() ? WeakHUD->GetKeyText(Action) : FText::GetEmpty(); });
	}
	if (UPlayerHUDSubsystem* HUD = UPlayerHUDSubsystem::Get(this))
	{
		HUD->OnCheckPressed.AddWeakLambda(this, [this]()
		{
			if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
			{
				Bus->PublishEventWithDetails(TAG_PlayerHUDOnboarding_Event_Checked, nullptr, FGameplayTagContainer(), 0.f, NAME_None);
			}
		});
	}
}

void UPlayerHUDOnboardingBridge::Deinitialize()
{
	if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(this))
	{
		Onboarding->SetScreenHintsDrawnElsewhere(false);
		Onboarding->UnregisterTextTokens(this);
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
