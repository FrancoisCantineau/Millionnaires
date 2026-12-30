#include "EndingScreenSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "EndingWidget.h"
#include "EndingsLog.h"
#include "EndingsSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Input/PlayerDevice.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

UEndingScreenSubsystem* UEndingScreenSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UEndingScreenSubsystem>() : nullptr;
}

bool UEndingScreenSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UEndingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (UEndingSubsystem* Endings = GameInstance ? GameInstance->GetSubsystem<UEndingSubsystem>() : nullptr)
	{
		ShowHandle = Endings->OnShow.AddUObject(this, &UEndingScreenSubsystem::HandleShow);
	}
}

void UEndingScreenSubsystem::Deinitialize()
{
	const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (UEndingSubsystem* Endings = GameInstance ? GameInstance->GetSubsystem<UEndingSubsystem>() : nullptr)
	{
		Endings->OnShow.Remove(ShowHandle);
	}
	if (Widget)
	{
		Widget->RemoveFromParent();
		PlayerDevice::SetScreenReadsGamepad(Widget, false);
		Widget = nullptr;
	}
	Super::Deinitialize();
}

APlayerController* UEndingScreenSubsystem::GetPlayer() const
{
	const UWorld* World = GetWorld();
	APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	return Player && Player->IsLocalController() ? Player : nullptr;
}

void UEndingScreenSubsystem::HandleShow(const FEndingShow& What)
{
	if (Widget)
	{
		return;
	}
	Current = What;
	// One frame for whatever held the keyboard to let go (Event.Ending.Begins).
	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UEndingScreenSubsystem::OpenScreen));
}

void UEndingScreenSubsystem::OpenScreen()
{
	APlayerController* Player = GetPlayer();
	if (Widget || !Player || !Player->GetLocalPlayer())
	{
		return;
	}
	const UEndingsSettings* Settings = GetDefault<UEndingsSettings>();
	UClass* WidgetClass = Settings->WidgetClass.IsNull() ? nullptr : Settings->WidgetClass.LoadSynchronous();
	Widget = CreateWidget<UEndingWidget>(Player, WidgetClass ? WidgetClass : UEndingWidget::StaticClass());
	if (!Widget)
	{
		UE_LOG(LogEndings, Warning, TEXT("The epilogue could not be shown."));
		return;
	}
	const UEndingSubsystem* Endings = UEndingSubsystem::Get(this);
	Widget->SetIsFocusable(true);
	Widget->Start(Current, Endings && Endings->CanStartNewGame());
	Widget->AddToViewport(Settings->ZOrder);
	PlayerDevice::SetScreenReadsGamepad(Widget, true);

	// Keys held now are released on the screen: the game must not keep them down.
	Player->FlushPressedKeys();
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Widget->TakeWidget());
	Player->SetInputMode(InputMode);
	Player->SetShowMouseCursor(true);
	bPausedByUs = !UGameplayStatics::IsGamePaused(Player) && UGameplayStatics::SetGamePaused(Player, true);
}

void UEndingScreenSubsystem::GiveInputBack() const
{
	if (APlayerController* Player = GetPlayer())
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->SetShowMouseCursor(false);
	}
}

void UEndingScreenSubsystem::GoOn()
{
	if (!Widget)
	{
		return;
	}
	Widget->RemoveFromParent();
	PlayerDevice::SetScreenReadsGamepad(Widget, false);
	Widget = nullptr;
	GiveInputBack();
	if (bPausedByUs)
	{
		UGameplayStatics::SetGamePaused(GetPlayer(), false);
		bPausedByUs = false;
	}
}

bool UEndingScreenSubsystem::NewGame()
{
	UEndingSubsystem* Endings = UEndingSubsystem::Get(this);
	if (!Endings || !Endings->StartNewGame())
	{
		return false;
	}
	// Still paused and still covered: the finished game must not live a last frame. The screen goes with the level.
	GiveInputBack();
	if (Widget)
	{
		Widget->SetIsEnabled(false);
	}
	return true;
}
