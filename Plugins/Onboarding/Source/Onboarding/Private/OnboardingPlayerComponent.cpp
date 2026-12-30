#include "OnboardingPlayerComponent.h"

#include "Engine/Engine.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "OnboardingHintWidget.h"
#include "OnboardingSettings.h"
#include "OnboardingSubsystem.h"

UOnboardingPlayerComponent::UOnboardingPlayerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UOnboardingPlayerComponent::IsLocallyControlledPawn() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn && Pawn->IsLocallyControlled() && Pawn->IsPlayerControlled();
}

void UOnboardingPlayerComponent::BeginPlay()
{
	Super::BeginPlay();
	UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(this);
	if (!Onboarding)
	{
		return;
	}
	// The pawn may be possessed after BeginPlay: a pawn without controller still registers (single player).
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (Pawn && Pawn->GetController() && !IsLocallyControlledPawn())
	{
		return;
	}
	Onboarding->RegisterPlayer(this);
	bPlayerRegistered = true;
	Onboarding->OnScreenHintChanged.AddDynamic(this, &UOnboardingPlayerComponent::HandleScreenHintChanged);
	CreateHintWidget();

	FOnboardingScreenHint Current;
	if (Onboarding->GetScreenHint(Current))
	{
		HandleScreenHintChanged(true, Current);
	}
}

void UOnboardingPlayerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(this); Onboarding && bPlayerRegistered)
	{
		Onboarding->OnScreenHintChanged.RemoveDynamic(this, &UOnboardingPlayerComponent::HandleScreenHintChanged);
		Onboarding->UnregisterPlayer(this);
	}
	bPlayerRegistered = false;
	if (HintWidget)
	{
		HintWidget->RemoveFromParent();
		HintWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UOnboardingPlayerComponent::CreateHintWidget()
{
	TSubclassOf<UOnboardingHintWidget> WidgetClass = HintWidgetClass;
	if (!WidgetClass)
	{
		WidgetClass = GetDefault<UOnboardingSettings>()->HintWidgetClass.LoadSynchronous();
	}
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!WidgetClass || !PC)
	{
		return;
	}
	HintWidget = CreateWidget<UOnboardingHintWidget>(PC, WidgetClass);
	if (HintWidget)
	{
		HintWidget->AddToViewport(HintWidgetZOrder);
		HintWidget->HideHint();
	}
}

void UOnboardingPlayerComponent::HandleScreenHintChanged(bool bVisible, const FOnboardingScreenHint& Hint)
{
	if (!HintWidget)
	{
		// Possessed after BeginPlay: try again now that there may be a controller.
		CreateHintWidget();
	}
	if (HintWidget)
	{
		if (bVisible)
		{
			HintWidget->ShowHint(Hint);
		}
		else
		{
			HintWidget->HideHint();
		}
	}
	else if (const UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(this); bVisible && GEngine
		&& GetDefault<UOnboardingSettings>()->bDebugScreenHints && !(Onboarding && Onboarding->AreScreenHintsDrawnElsewhere()))
	{
		GEngine->AddOnScreenDebugMessage((uint64)GetTypeHash(Hint.LessonTag), 8.f, FColor::White, Hint.Text.ToString());
	}
}

void UOnboardingPlayerComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	if (!bPlayerRegistered || !Tag.IsValid())
	{
		return;
	}
	if (PressFilters.FindOrAdd(Tag).IsNewPress(TriggerEvent))
	{
		if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(this))
		{
			Onboarding->NotifyInput(Tag);
		}
	}
}
