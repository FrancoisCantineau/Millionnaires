#include "SoundCueSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Comfort/PlayerComfort.h"
#include "Core/GameplayEventContext.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Sound/SoundBase.h"
#include "SoundCueWidget.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "Accessibility"

namespace SoundCuePrivate
{
	constexpr double FadeSeconds = 0.5;
	/** Three creatures around the player are two lines, not a wall of text. */
	constexpr int32 MaxOfSameCue = 2;
	/** Steeper than this, the sound comes from another deck. */
	constexpr float OtherDeckHeight = 250.f;
}

USoundCueSubsystem* USoundCueSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<USoundCueSubsystem>() : nullptr;
}

bool USoundCueSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId USoundCueSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USoundCueSubsystem, STATGROUP_Tickables);
}

void USoundCueSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	PlayerComfort::OnImportantSound().AddUObject(this, &USoundCueSubsystem::HandleSound);
	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	if (!Bus)
	{
		return;
	}
	const TArray<FSoundCueRule>& Rules = GetDefault<UAccessibilitySettings>()->SoundCues;
	for (int32 Index = 0; Index < Rules.Num(); ++Index)
	{
		const FGameplayTag Tag = Rules[Index].Event.IsNone() ? FGameplayTag()
			: FGameplayTag::RequestGameplayTag(Rules[Index].Event, /*ErrorIfNotFound*/ false);
		if (Tag.IsValid())
		{
			EventHandles.Emplace(Tag, Bus->SubscribeNative(Tag, this, [this, Index](const FEventContext& Context) { HandleEvent(Index, Context); }));
		}
	}
}

void USoundCueSubsystem::Deinitialize()
{
	PlayerComfort::OnImportantSound().RemoveAll(this);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Entry : EventHandles)
		{
			Bus->Unsubscribe(Entry.Key, Entry.Value);
		}
	}
	EventHandles.Reset();
	if (Widget)
	{
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
	Super::Deinitialize();
}

// ---- Heard ----

bool USoundCueSubsystem::IsWritten(ESoundCueKind Kind)
{
	const ESoundCueMode Mode = GetDefault<UAccessibilityPreferences>()->SoundCues;
	return Mode == ESoundCueMode::All || (Mode == ESoundCueMode::Important && Kind != ESoundCueKind::Ambient);
}

void USoundCueSubsystem::ReportSound(FName Id, const AActor* Source, FVector Location, bool bPlaced)
{
	if (GetDefault<UAccessibilityPreferences>()->SoundCues == ESoundCueMode::Off || Id.IsNone())
	{
		return;
	}
	for (const FSoundCueRule& Rule : GetDefault<UAccessibilitySettings>()->SoundCues)
	{
		if (Rule.Sound == Id)
		{
			ApplyRule(Rule, Source, Location, bPlaced);
			return;
		}
	}
}

void USoundCueSubsystem::HandleSound(const AActor& Source, const USoundBase& Sound, const FVector& Location)
{
	if (Source.GetWorld() != GetWorld())
	{
		return; // another window of the editor
	}
	FString Name = Sound.GetName();
	int32 Underscore = INDEX_NONE;
	if (Name.FindLastChar(TEXT('_'), Underscore) && Name.RightChop(Underscore + 1).IsNumeric())
	{
		Name.LeftInline(Underscore);
	}
	ReportSound(FName(*Name), &Source, Location, true);
}

void USoundCueSubsystem::HandleEvent(int32 RuleIndex, const FEventContext& Context)
{
	const TArray<FSoundCueRule>& Rules = GetDefault<UAccessibilitySettings>()->SoundCues;
	if (!Rules.IsValidIndex(RuleIndex))
	{
		return;
	}
	const FSoundCueRule& Rule = Rules[RuleIndex];
	if (!Rule.Name.IsNone() && Context.Name != Rule.Name && !Context.Name.ToString().StartsWith(Rule.Name.ToString() + TEXT("_")))
	{
		return;
	}
	const AActor* Source = Context.Sender.Get();
	const FVector Location = Context.Location.IsZero() && Source ? Source->GetActorLocation() : Context.Location;
	ApplyRule(Rule, Source, Location, !Location.IsZero());
}

void USoundCueSubsystem::ApplyRule(const FSoundCueRule& Rule, const AActor* Source, const FVector& Location, bool bPlaced)
{
	FVector Listener;
	FRotator Rotation;
	if (bPlaced && Rule.MaxDistance > 0.f && GetListener(Listener, Rotation)
		&& FVector::DistSquared(Listener, Location) > FMath::Square(Rule.MaxDistance))
	{
		return;
	}
	ShowCue(Rule.Cue, Rule.Kind, Source, Location, bPlaced);
}

void USoundCueSubsystem::ShowCue(FName Cue, ESoundCueKind Kind, const AActor* Source, FVector Location, bool bPlaced)
{
	const UWorld* World = GetWorld();
	if (!World || Cue.IsNone() || !IsWritten(Kind))
	{
		return;
	}

	// The same sound again, or another one just beside it: the line that is there goes on.
	const double Now = World->GetTimeSeconds();
	const float Merge = GetDefault<UAccessibilitySettings>()->SameSoundDistance;
	FActiveCue* Nearest = nullptr;
	double NearestDistance = 0.0;
	int32 Same = 0;
	for (FActiveCue& Other : Cues)
	{
		if (Other.Cue != Cue)
		{
			continue;
		}
		++Same;
		const bool bSameSource = Source && Other.Source.Get() == Source;
		const double Distance = bSameSource || !bPlaced || !Other.bPlaced ? 0.0 : FVector::Dist(Other.Location, Location);
		if (!Nearest || Distance < NearestDistance)
		{
			Nearest = &Other;
			NearestDistance = Distance;
		}
	}
	if (!Nearest || (NearestDistance > Merge && Same < SoundCuePrivate::MaxOfSameCue))
	{
		Nearest = &Cues.AddDefaulted_GetRef();
		Nearest->Cue = Cue;
		Nearest->FirstTime = Now;
	}
	Nearest->Kind = Kind;
	Nearest->Source = Source;
	Nearest->Location = Location;
	Nearest->bPlaced = bPlaced;
	Nearest->LastTime = Now;
	MakeRoom();
}

void USoundCueSubsystem::MakeRoom()
{
	const int32 Max = FMath::Max(1, GetDefault<UAccessibilitySettings>()->MaxSoundCues);
	while (Cues.Num() > Max)
	{
		// The least important goes, the oldest first.
		int32 Worst = 0;
		for (int32 Index = 1; Index < Cues.Num(); ++Index)
		{
			const FActiveCue& A = Cues[Index];
			const FActiveCue& B = Cues[Worst];
			if (A.Kind != B.Kind ? A.Kind > B.Kind : A.LastTime < B.LastTime)
			{
				Worst = Index;
			}
		}
		Cues.RemoveAt(Worst);
	}
}

// ---- Each frame ----

bool USoundCueSubsystem::GetListener(FVector& OutLocation, FRotator& OutRotation) const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return false;
	}
	PC->GetPlayerViewPoint(OutLocation, OutRotation);
	return true;
}

void USoundCueSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	const double Seconds = GetDefault<UAccessibilitySettings>()->SoundCueSeconds;
	Cues.RemoveAll([Now, Seconds](const FActiveCue& Cue) { return Now - Cue.LastTime > Seconds || !IsWritten(Cue.Kind); });
	BuildLines();
	UpdateWidget(*PC);
}

FText USoundCueSubsystem::GetCueText(FName Cue)
{
	return GameText::Get(FName(*(TEXT("SoundCue.") + Cue.ToString())), FText::FromName(Cue));
}

void USoundCueSubsystem::BuildLines()
{
	Lines.Reset();
	FVector Listener;
	FRotator Rotation;
	const UWorld* World = GetWorld();
	if (Cues.IsEmpty() || !World || !GetListener(Listener, Rotation))
	{
		return;
	}
	const UAccessibilitySettings* Settings = GetDefault<UAccessibilitySettings>();
	const double Now = World->GetTimeSeconds();
	const APlayerController* PC = World->GetFirstPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;

	Cues.StableSort([](const FActiveCue& A, const FActiveCue& B) { return A.Kind != B.Kind ? A.Kind < B.Kind : A.FirstTime < B.FirstTime; });
	for (const FActiveCue& Cue : Cues)
	{
		FSoundCueLine& Line = Lines.AddDefaulted_GetRef();
		Line.Text = GetCueText(Cue.Cue);
		Line.Kind = Cue.Kind;
		Line.Opacity = FMath::Clamp(static_cast<float>((Settings->SoundCueSeconds - (Now - Cue.LastTime)) / SoundCuePrivate::FadeSeconds), 0.f, 1.f);

		// Where it was heard, not where its author went since.
		const FVector Away = Cue.Location - Listener;
		if (!Cue.bPlaced || (Pawn && Cue.Source.Get() == Pawn))
		{
			continue;
		}
		if (Away.Size2D() >= Settings->NoArrowDistance)
		{
			Line.bArrow = true;
			Line.Angle = FMath::FindDeltaAngleDegrees(static_cast<float>(Rotation.Yaw), static_cast<float>(Away.Rotation().Yaw));
		}
		if (Away.Z > SoundCuePrivate::OtherDeckHeight)
		{
			Line.Text = FText::Format(GameText::Get(TEXT("Accessibility.Cue.Above"), LOCTEXT("Above", "{0} (above)")), Line.Text);
		}
		else if (Away.Z < -SoundCuePrivate::OtherDeckHeight)
		{
			Line.Text = FText::Format(GameText::Get(TEXT("Accessibility.Cue.Below"), LOCTEXT("Below", "{0} (below)")), Line.Text);
		}
	}
}

void USoundCueSubsystem::UpdateWidget(APlayerController& PC)
{
	if (!Widget && Lines.Num() > 0)
	{
		Widget = CreateWidget<USoundCueWidget>(&PC, USoundCueWidget::StaticClass());
		if (Widget)
		{
			Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
			Widget->AddToViewport(GetDefault<UAccessibilitySettings>()->ZOrder);
		}
	}
	if (Widget)
	{
		Widget->Lines = Lines;
	}
}

TArray<FSoundCueLine> USoundCueSubsystem::MakeExample()
{
	TArray<FSoundCueLine> Example;
	const auto Add = [&Example](const FText& Text, ESoundCueKind Kind, bool bArrow, float Angle)
	{
		if (IsWritten(Kind))
		{
			FSoundCueLine& Line = Example.AddDefaulted_GetRef();
			Line.Text = Text;
			Line.Kind = Kind;
			Line.bArrow = bArrow;
			Line.Angle = Angle;
		}
	};
	Add(GameText::Get(TEXT("Accessibility.Example.Danger"), LOCTEXT("ExampleDanger", "Steps")), ESoundCueKind::Danger, true, 130.f);
	Add(GameText::Get(TEXT("Accessibility.Example.Alert"), LOCTEXT("ExampleAlert", "Intercom ringing")), ESoundCueKind::Alert, true, -40.f);
	Add(GameText::Get(TEXT("Accessibility.Example.Ambient"), LOCTEXT("ExampleAmbient", "The hull creaks")), ESoundCueKind::Ambient, false, 0.f);
	return Example;
}

bool USoundCueSubsystem::Try(FName Id)
{
	for (const FSoundCueRule& Rule : GetDefault<UAccessibilitySettings>()->SoundCues)
	{
		if (Rule.Cue == Id || (!Rule.Sound.IsNone() && Rule.Sound == Id))
		{
			FVector Listener = FVector::ZeroVector;
			FRotator Rotation = FRotator::ZeroRotator;
			GetListener(Listener, Rotation);
			ShowCue(Rule.Cue, Rule.Kind, nullptr, Listener + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * 1000.f, true);
			return true;
		}
	}
	return false;
}

#undef LOCTEXT_NAMESPACE
