#include "CrewRelayChoiceSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "CrewRelayChoiceWidget.h"
#include "CrewRelaySubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Input/PlayerDevice.h"

namespace CrewRelayChoicePrivate
{
	/** Above the HUD (40), under the subtitles (50: the radio goes on) and the pause menu. */
	constexpr int32 ZOrder = 45;
}

bool UCrewRelayChoiceSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCrewRelayChoiceSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(&InWorld))
	{
		Relay->ShowChoice.BindUObject(this, &UCrewRelayChoiceSubsystem::Show);
	}
}

void UCrewRelayChoiceSubsystem::Deinitialize()
{
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(GetWorld()))
	{
		Relay->ShowChoice.Unbind();
	}
	Close();
	Super::Deinitialize();
}

bool UCrewRelayChoiceSubsystem::Show(const TArray<FCrewRelayCandidate>& Candidates, float Seconds)
{
	const UWorld* World = GetWorld();
	APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	if (!Player || !Player->IsLocalController())
	{
		return false;
	}
	Close();
	Widget = CreateWidget<UCrewRelayChoiceWidget>(Player, UCrewRelayChoiceWidget::StaticClass());
	if (!Widget)
	{
		return false;
	}
	Widget->SetIsFocusable(true);
	Widget->Start(this, Candidates, Seconds);
	Widget->AddToViewport(CrewRelayChoicePrivate::ZOrder);
	PlayerDevice::SetScreenReadsGamepad(Widget, true);
	Player->FlushPressedKeys();
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Widget->TakeWidget());
	Player->SetInputMode(InputMode);
	Player->SetShowMouseCursor(true);
	return true;
}

void UCrewRelayChoiceSubsystem::Choose(FName CrewId)
{
	Close();
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(GetWorld()))
	{
		Relay->ChooseRelay(CrewId);
	}
}

void UCrewRelayChoiceSubsystem::Close()
{
	if (!Widget)
	{
		return;
	}
	Widget->RemoveFromParent();
	PlayerDevice::SetScreenReadsGamepad(Widget, false);
	Widget = nullptr;
	const UWorld* World = GetWorld();
	if (APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr)
	{
		Player->SetShowMouseCursor(false);
		Player->SetInputMode(FInputModeGameOnly());
	}
}
