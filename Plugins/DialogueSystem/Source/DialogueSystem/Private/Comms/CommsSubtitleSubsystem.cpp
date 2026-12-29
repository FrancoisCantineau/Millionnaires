#include "Comms/CommsSubtitleSubsystem.h"

#include "Comms/CommsSubsystem.h"
#include "Comms/CommsSubtitleSettings.h"
#include "DialogueSpeaker.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

UCommsSubtitleSubsystem* UCommsSubtitleSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UCommsSubtitleSubsystem>() : nullptr;
}

bool UCommsSubtitleSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UCommsSubtitleSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UCommsSubsystem* Radio = InWorld.GetSubsystem<UCommsSubsystem>())
	{
		Radio->OnMessageStarted.AddDynamic(this, &UCommsSubtitleSubsystem::HandleMessageStarted);
		Radio->OnMessageEnded.AddDynamic(this, &UCommsSubtitleSubsystem::HandleMessageEnded);
	}
}

void UCommsSubtitleSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ExpireTimer);
		if (UCommsSubsystem* Radio = World->GetSubsystem<UCommsSubsystem>())
		{
			Radio->OnMessageStarted.RemoveDynamic(this, &UCommsSubtitleSubsystem::HandleMessageStarted);
			Radio->OnMessageEnded.RemoveDynamic(this, &UCommsSubtitleSubsystem::HandleMessageEnded);
		}
	}
	LiveLines.Reset();
	if (Widget)
	{
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
	Super::Deinitialize();
}

double UCommsSubtitleSubsystem::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

void UCommsSubtitleSubsystem::HandleMessageStarted(const FCommsMessage& Message, float Duration)
{
	FCommsSubtitleLine Line;
	Line.Text = Message.Text;
	if (const UDialogueSpeaker* Speaker = Message.Speaker)
	{
		Line.Speaker = Speaker->DisplayName;
		Line.SpeakerColor = Speaker->NameColor;
	}
	AddLine(Line, Duration, true);
}

void UCommsSubtitleSubsystem::HandleMessageEnded(const FCommsMessage& Message, bool bInterrupted)
{
	if (LiveLines.RemoveAll([](const FLiveLine& Live) { return Live.bFromRadio; }) > 0)
	{
		Redraw();
	}
}

void UCommsSubtitleSubsystem::ShowLine(FText Speaker, FLinearColor SpeakerColor, FText Text, float Duration)
{
	FCommsSubtitleLine Line;
	Line.Speaker = Speaker;
	Line.SpeakerColor = SpeakerColor;
	Line.Text = Text;
	AddLine(Line, Duration, false);
}

void UCommsSubtitleSubsystem::ApplyPreferences()
{
	if (!GetDefault<UCommsSubtitlePreferences>()->bShow)
	{
		LiveLines.Reset();
	}
	if (Widget)
	{
		Redraw();
	}
}

void UCommsSubtitleSubsystem::AddLine(const FCommsSubtitleLine& Line, float Duration, bool bFromRadio)
{
	const UCommsSubtitleSettings* Settings = GetDefault<UCommsSubtitleSettings>();
	if (!Settings->bShowSubtitles || !GetDefault<UCommsSubtitlePreferences>()->bShow || Line.Text.IsEmpty())
	{
		return;
	}
	FLiveLine& Live = LiveLines.AddDefaulted_GetRef();
	Live.Line = Line;
	Live.bFromRadio = bFromRadio;
	// About 15 characters read per second, plus the time to look down.
	Live.EndsAt = Now() + (Duration > 0.f ? Duration : 1.5f + Line.Text.ToString().Len() / 15.f);
	while (LiveLines.Num() > FMath::Max(1, Settings->MaxLines))
	{
		LiveLines.RemoveAt(0);
	}
	Redraw();
	Expire();
}

void UCommsSubtitleSubsystem::Expire()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const double Time = Now();
	if (LiveLines.RemoveAll([Time](const FLiveLine& Live) { return Live.EndsAt <= Time + 0.01; }) > 0)
	{
		Redraw();
	}
	World->GetTimerManager().ClearTimer(ExpireTimer);
	if (LiveLines.Num() > 0)
	{
		double Next = LiveLines[0].EndsAt;
		for (const FLiveLine& Live : LiveLines)
		{
			Next = FMath::Min(Next, Live.EndsAt);
		}
		World->GetTimerManager().SetTimer(ExpireTimer, FTimerDelegate::CreateUObject(this, &UCommsSubtitleSubsystem::Expire),
			FMath::Max(0.05f, static_cast<float>(Next - Time)), false);
	}
}

void UCommsSubtitleSubsystem::Redraw()
{
	if (!Widget)
	{
		UWorld* World = GetWorld();
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		if (!PC || !PC->IsLocalController() || LiveLines.Num() == 0)
		{
			return;
		}
		const UCommsSubtitleSettings* Settings = GetDefault<UCommsSubtitleSettings>();
		UClass* WidgetClass = Settings->WidgetClass.LoadSynchronous();
		Widget = CreateWidget<UCommsSubtitleWidget>(PC, WidgetClass ? WidgetClass : UCommsSubtitleWidget::StaticClass());
		if (!Widget)
		{
			return;
		}
		Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
		Widget->AddToViewport(Settings->ZOrder);
	}
	TArray<FCommsSubtitleLine> Lines;
	for (const FLiveLine& Live : LiveLines)
	{
		Lines.Add(Live.Line);
	}
	Widget->SetLines(Lines);
}
