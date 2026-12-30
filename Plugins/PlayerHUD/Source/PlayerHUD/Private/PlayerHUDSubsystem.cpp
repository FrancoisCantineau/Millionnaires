#include "PlayerHUDSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Core/GameplayEventContext.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "Input/PlayerDevice.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "PlayerHUDSettings.h"
#include "PlayerHUDWidget.h"

namespace PlayerHUDPrivate
{
	constexpr float GatherInterval = 0.1f;
	/** The whole HUD going away (a terminal, a menu) or coming back. */
	constexpr float MasterFadeSeconds = 0.2f;
	/** A prompt must not lag behind the look. */
	constexpr float PromptFadeSeconds = 0.12f;
	constexpr float HurtFadeSeconds = 1.4f;
	constexpr float RiseStep = 0.01f;

	static bool SameText(const FText& A, const FText& B)
	{
		return A.EqualTo(B);
	}

	static bool SameLines(const FHUDObjective& A, const FHUDObjective& B)
	{
		if (A.Lines.Num() != B.Lines.Num() || A.Details.Num() != B.Details.Num())
		{
			return false;
		}
		for (int32 Index = 0; Index < A.Lines.Num(); ++Index)
		{
			if (A.Lines[Index].bDone != B.Lines[Index].bDone || !SameText(A.Lines[Index].Text, B.Lines[Index].Text))
			{
				return false;
			}
		}
		for (int32 Index = 0; Index < A.Details.Num(); ++Index)
		{
			if (!SameText(A.Details[Index], B.Details[Index]))
			{
				return false; // a part found
			}
		}
		return true;
	}
}

UPlayerHUDSubsystem* UPlayerHUDSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UPlayerHUDSubsystem>() : nullptr;
}

bool UPlayerHUDSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UPlayerHUDSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPlayerHUDSubsystem, STATGROUP_Tickables);
}

double UPlayerHUDSubsystem::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

void UPlayerHUDSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	if (!Bus)
	{
		return;
	}
	const TArray<FHUDHideBetween>& Pairs = GetDefault<UPlayerHUDSettings>()->HideBetween;
	for (int32 Index = 0; Index < Pairs.Num(); ++Index)
	{
		const FGameplayTag Start = FGameplayTag::RequestGameplayTag(Pairs[Index].Start, /*ErrorIfNotFound*/ false);
		const FGameplayTag End = FGameplayTag::RequestGameplayTag(Pairs[Index].End, /*ErrorIfNotFound*/ false);
		if (!Start.IsValid() || !End.IsValid())
		{
			continue; // the plugin that publishes them is absent
		}
		EventHandles.Emplace(Start, Bus->SubscribeNative(Start, this, [this, Index](const FEventContext& Context)
		{
			// Someone else than the player can use a terminal.
			const APawn* Who = Cast<APawn>(Context.Instigator.Get());
			if (!Who || !LastPawn.IsValid() || Who == LastPawn.Get())
			{
				HiddenByEvents.Add(Index);
			}
		}));
		EventHandles.Emplace(End, Bus->SubscribeNative(End, this, [this, Index](const FEventContext& Context)
		{
			const APawn* Who = Cast<APawn>(Context.Instigator.Get());
			if (!Who || !LastPawn.IsValid() || Who == LastPawn.Get())
			{
				HiddenByEvents.Remove(Index);
			}
		}));
	}
}

void UPlayerHUDSubsystem::Deinitialize()
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Entry : EventHandles)
		{
			Bus->Unsubscribe(Entry.Key, Entry.Value);
		}
	}
	EventHandles.Reset();
	DropWidget();
	Super::Deinitialize();
}

// ---- Feeding ----

void UPlayerHUDSubsystem::Wake(FFade& Element) const
{
	Element.AwakeUntil = Now() + GetDefault<UPlayerHUDSettings>()->StaySeconds;
}

void UPlayerHUDSubsystem::SetGauge(const FHUDGauge& Gauge)
{
	if (!bGathering || Gauge.Id.IsNone())
	{
		return;
	}
	const float Ratio = FMath::Clamp(Gauge.Ratio, 0.f, 1.f);
	FGaugeElement* Found = Gauges.FindByPredicate([&Gauge](const FGaugeElement& Other) { return Other.Data.Id == Gauge.Id; });
	bool bWake = false;
	if (!Found)
	{
		Found = &Gauges.AddDefaulted_GetRef();
		bWake = true;
	}
	else
	{
		Found->LowestRatio = FMath::Min(Found->LowestRatio, Ratio);
		bWake = Found->Data.Alert != Gauge.Alert || Found->Data.bActive != Gauge.bActive;
		bWake |= !PlayerHUDPrivate::SameText(Found->Data.Value, Gauge.Value);
		bWake |= Ratio >= Found->LowestRatio + PlayerHUDPrivate::RiseStep;
		bWake |= Ratio <= Found->ShownRatio - FMath::Max(Gauge.WakeStep, 0.001f);
	}
	Found->Data = Gauge;
	Found->Data.Ratio = Ratio;
	Found->bPresent = true;
	if (bWake)
	{
		Found->ShownRatio = Ratio;
		Found->LowestRatio = Ratio;
		Wake(*Found);
	}
}

void UPlayerHUDSubsystem::SetWeapon(const FHUDWeapon& InWeapon)
{
	if (!bGathering)
	{
		return;
	}
	const FHUDWeapon& Old = Weapon.Data;
	const bool bCondition = InWeapon.Condition >= 0.f && FMath::FloorToInt(InWeapon.Condition * 10.f) != FMath::FloorToInt(Old.Condition * 10.f);
	if (Weapon.AwakeUntil <= 0.0 || bCondition || !PlayerHUDPrivate::SameText(Old.Name, InWeapon.Name) || !PlayerHUDPrivate::SameText(Old.Ammo, InWeapon.Ammo)
		|| !PlayerHUDPrivate::SameText(Old.Reserve, InWeapon.Reserve) || !PlayerHUDPrivate::SameText(Old.Status, InWeapon.Status))
	{
		Wake(Weapon);
	}
	Weapon.Data = InWeapon;
	Weapon.bPresent = true;
}

void UPlayerHUDSubsystem::SetObjective(const FHUDObjective& InObjective)
{
	if (!bGathering)
	{
		return;
	}
	const FHUDObjective& Old = Objective.Data;
	if (Objective.AwakeUntil <= 0.0 || !PlayerHUDPrivate::SameText(Old.Title, InObjective.Title)
		|| !PlayerHUDPrivate::SameText(Old.Status, InObjective.Status) || !PlayerHUDPrivate::SameLines(Old, InObjective))
	{
		Wake(Objective);
	}
	Objective.Data = InObjective;
	Objective.bPresent = true;
}

void UPlayerHUDSubsystem::SetPrompt(const FHUDPrompt& InPrompt)
{
	if (!bGathering || InPrompt.Text.IsEmpty())
	{
		return;
	}
	Prompt.Data = InPrompt;
	Prompt.bPresent = true;
}

void UPlayerHUDSubsystem::SetProgress(const FHUDProgress& InProgress)
{
	if (!bGathering)
	{
		return;
	}
	if (!Progress.bPresent)
	{
		// First of this gathering: the ones of the previous gathering stayed for the fade.
		Progress.Data.Reset();
		Progress.bPresent = true;
	}
	Progress.Data.RemoveAll([&InProgress](const FHUDProgress& Other) { return Other.Id == InProgress.Id; });
	Progress.Data.Add(InProgress);
}

void UPlayerHUDSubsystem::SetRadioLog(const TArray<FHUDRadioLine>& Lines)
{
	if (!bGathering || Lines.IsEmpty())
	{
		return;
	}
	Radio.Data = Lines;
	Radio.bPresent = true;
}

void UPlayerHUDSubsystem::ShowNotice(const FHUDNotice& Notice, float Seconds)
{
	if (Notice.Text.IsEmpty())
	{
		HideNotice(Notice.Id);
		return;
	}
	FNoticeElement* Found = Notice.Id.IsNone() ? nullptr
		: Notices.FindByPredicate([&Notice](const FNoticeElement& Other) { return Other.Data.Id == Notice.Id; });
	if (!Found)
	{
		Found = &Notices.AddDefaulted_GetRef();
	}
	Found->Data = Notice;
	if (Notice.Id.IsNone())
	{
		// Its own id, so the widget can follow it.
		static int32 Count = 0;
		Found->Data.Id = FName(TEXT("Notice"), ++Count);
	}
	Found->bPresent = true;
	Found->EndsAt = Seconds > 0.f ? Now() + Seconds : 0.0;
}

void UPlayerHUDSubsystem::HideNotice(FName Id)
{
	for (FNoticeElement& Notice : Notices)
	{
		if (Notice.Data.Id == Id)
		{
			Notice.bPresent = false;
		}
	}
}

void UPlayerHUDSubsystem::NotifyHurt(float Share)
{
	if (Share > 0.f)
	{
		// A scratch shows, a third of the health is already the maximum.
		Hurt = FMath::Max(Hurt, FMath::Clamp(0.25f + Share * 2.25f, 0.f, 1.f));
	}
}

void UPlayerHUDSubsystem::SetHidden(FName Source, bool bHidden)
{
	if (bHidden)
	{
		HiddenBy.Add(Source);
	}
	else
	{
		HiddenBy.Remove(Source);
	}
}

void UPlayerHUDSubsystem::ShowEverything(float Seconds)
{
	CheckUntil = FMath::Max(CheckUntil, Now() + Seconds);
}

void UPlayerHUDSubsystem::WakeElement(FName Element)
{
	if (Element == HUDElement::Weapon)
	{
		Wake(Weapon);
	}
	else if (Element == HUDElement::Objective)
	{
		Wake(Objective);
	}
	else if (Element == HUDElement::Radio)
	{
		Wake(Radio);
	}
	else if (FGaugeElement* Gauge = Gauges.FindByPredicate([Element](const FGaugeElement& Other) { return Other.Data.Id == Element; }))
	{
		Wake(*Gauge);
	}
}

// ---- Each frame ----

void UPlayerHUDSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	const UPlayerHUDPreferences* Preferences = GetDefault<UPlayerHUDPreferences>();
	const bool bHidden = ComputeHidden(*PC);
	const float MasterTarget = bHidden ? 0.f : FMath::Clamp(Preferences->Opacity, 0.2f, 1.f);
	MasterAlpha = FMath::FInterpConstantTo(MasterAlpha, MasterTarget, DeltaTime, 1.f / PlayerHUDPrivate::MasterFadeSeconds);
	if (!bHidden)
	{
		UpdateInput(*PC);
	}

	GatherCountdown -= DeltaTime;
	bGathered = GatherCountdown <= 0.f;
	if (bGathered)
	{
		GatherCountdown = PlayerHUDPrivate::GatherInterval;
		Gather(PC->GetPawn());
	}

	Hurt = FMath::Max(0.f, Hurt - DeltaTime / PlayerHUDPrivate::HurtFadeSeconds);
	UpdateFades(DeltaTime);
	UpdateWidget(*PC);
}

void UPlayerHUDSubsystem::Gather(APawn* Pawn)
{
	if (Pawn != LastPawn.Get())
	{
		// Another body: nothing of the old one stays, and the player takes stock of the new one.
		LastPawn = Pawn;
		Gauges.Reset();
		Weapon = TElement<FHUDWeapon>();
		Prompt = TElement<FHUDPrompt>();
		Progress = TElement<TArray<FHUDProgress>>();
		HiddenByEvents.Reset();
		Hurt = 0.f;
		const float Seconds = GetDefault<UPlayerHUDSettings>()->NewPawnSeconds;
		if (Pawn && Seconds > 0.f)
		{
			ShowEverything(Seconds);
		}
	}

	for (FGaugeElement& Gauge : Gauges)
	{
		Gauge.bPresent = false;
	}
	Weapon.bPresent = false;
	Objective.bPresent = false;
	Prompt.bPresent = false;
	Progress.bPresent = false;
	Radio.bPresent = false;

	bGathering = true;
	if (bDemo)
	{
		FillDemo();
	}
	else if (Pawn)
	{
		OnGather.Broadcast(*this, *Pawn);
		OnGatherHUD.Broadcast(this, Pawn);
	}
	bGathering = false;
}

bool UPlayerHUDSubsystem::ComputeHidden(const APlayerController& PC) const
{
	const UPlayerHUDSettings* Settings = GetDefault<UPlayerHUDSettings>();
	if (!Settings->bShowHUD || !IsHUDShown())
	{
		return true;
	}
	if (bDemo)
	{
		return false;
	}
	if (HiddenBy.Num() > 0 || HiddenByEvents.Num() > 0 || !PC.GetPawn())
	{
		return true;
	}
	return (Settings->bHideWithCursor && PC.bShowMouseCursor)
		|| (Settings->bHideAwayFromBody && PC.GetViewTarget() != PC.GetPawn());
}

void UPlayerHUDSubsystem::UpdateInput(const APlayerController& PC)
{
	const UPlayerHUDSettings* Settings = GetDefault<UPlayerHUDSettings>();
	const bool bCheck = Settings->CheckKeys.ContainsByPredicate([&PC](const FKey& Key) { return Key.IsValid() && PC.IsInputKeyDown(Key); });
	if (bCheck)
	{
		ShowEverything(Settings->CheckSeconds);
		if (!bCheckHeld)
		{
			OnCheckPressed.Broadcast();
		}
	}
	bCheckHeld = bCheck;

	// The device in the player's hands, for the key names.
	if (PlayerDevice::HasProvider())
	{
		return;
	}
	double MouseX = 0.0;
	double MouseY = 0.0;
	PC.GetInputMouseDelta(MouseX, MouseY);
	if (!FMath::IsNearlyZero(MouseX) || !FMath::IsNearlyZero(MouseY))
	{
		bGamepad = false;
	}
	else
	{
		for (const FKey& Axis : { EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY, EKeys::Gamepad_RightX, EKeys::Gamepad_RightY })
		{
			if (FMath::Abs(PC.GetInputAnalogKeyState(Axis)) > 0.3f)
			{
				bGamepad = true;
				break;
			}
		}
	}
}

bool UPlayerHUDSubsystem::IsGamepadInHand() const
{
	return PlayerDevice::HasProvider() ? PlayerDevice::IsUsingGamepad() : bGamepad;
}

TArray<FKey> UPlayerHUDSubsystem::GetKeys(const UInputAction* Action) const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const ULocalPlayer* Player = PC ? PC->GetLocalPlayer() : nullptr;
	const UEnhancedInputLocalPlayerSubsystem* Input = Player ? Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	return Input && Action ? Input->QueryKeysMappedToAction(Action) : TArray<FKey>();
}

FText UPlayerHUDSubsystem::GetKeyText(const UInputAction* Action) const
{
	return PlayerDevice::GetActionKeyName(Action, GetKeys(Action), IsGamepadInHand());
}

void UPlayerHUDSubsystem::SetPromptKey(FHUDPrompt& InOutPrompt, const UInputAction* Action) const
{
	FKey Key;
	InOutPrompt.Key = PlayerDevice::GetActionKeyName(Action, GetKeys(Action), IsGamepadInHand(), &Key);
	InOutPrompt.KeyIcon = PlayerDevice::GetKeyIcon(Key);
}

FText UPlayerHUDSubsystem::GetCheckKeyText() const
{
	return PlayerDevice::GetKeyName(PlayerDevice::PickKey(GetDefault<UPlayerHUDSettings>()->CheckKeys, IsGamepadInHand()));
}

bool UPlayerHUDSubsystem::ShouldShow(const FFade& Element, FName Id, bool bAlert) const
{
	if (!Element.bPresent)
	{
		return false;
	}
	switch (GetElementMode(Id))
	{
	case EHUDVisibility::Always:
		return true;
	case EHUDVisibility::Never:
		return false;
	default:
		break;
	}
	const double Time = Now();
	return bAlert || Time < Element.AwakeUntil || Time < CheckUntil;
}

void UPlayerHUDSubsystem::Fade(FFade& Element, bool bShow, float DeltaTime) const
{
	const UPlayerHUDSettings* Settings = GetDefault<UPlayerHUDSettings>();
	const float Seconds = FMath::Max(bShow ? Settings->FadeInSeconds : Settings->FadeOutSeconds, 0.01f);
	Element.Alpha = FMath::FInterpConstantTo(Element.Alpha, bShow ? 1.f : 0.f, DeltaTime, 1.f / Seconds);
}

void UPlayerHUDSubsystem::UpdateFades(float DeltaTime)
{
	for (FGaugeElement& Gauge : Gauges)
	{
		Fade(Gauge, ShouldShow(Gauge, Gauge.Data.Id, Gauge.Data.Alert != EHUDAlert::Normal && !Gauge.Data.bQuiet), DeltaTime);
	}
	Gauges.RemoveAll([](const FGaugeElement& Gauge) { return !Gauge.bPresent && Gauge.Alpha <= 0.f; });

	Fade(Weapon, ShouldShow(Weapon, HUDElement::Weapon, Weapon.Data.Alert == EHUDAlert::Critical), DeltaTime);
	if (!Weapon.bPresent && Weapon.Alpha <= 0.f)
	{
		Weapon.AwakeUntil = 0.0; // the next weapon taken out comes up
	}
	Fade(Objective, ShouldShow(Objective, HUDElement::Objective), DeltaTime);
	if (!Objective.bPresent && Objective.Alpha <= 0.f)
	{
		Objective.AwakeUntil = 0.0;
	}
	Fade(Radio, ShouldShow(Radio, HUDElement::Radio), DeltaTime);

	// What the player looks at or works on: there or not, no "when it changes".
	const bool bPrompts = GetElementMode(HUDElement::Prompt) != EHUDVisibility::Never;
	const float PromptSpeed = 1.f / PlayerHUDPrivate::PromptFadeSeconds;
	Prompt.Alpha = FMath::FInterpConstantTo(Prompt.Alpha, Prompt.bPresent && bPrompts ? 1.f : 0.f, DeltaTime, PromptSpeed);
	Progress.Alpha = FMath::FInterpConstantTo(Progress.Alpha, Progress.bPresent && bPrompts ? 1.f : 0.f, DeltaTime, PromptSpeed);

	const bool bNotices = GetElementMode(HUDElement::Notices) != EHUDVisibility::Never;
	const double Time = Now();
	for (FNoticeElement& Notice : Notices)
	{
		if (Notice.EndsAt > 0.0 && Time >= Notice.EndsAt)
		{
			Notice.bPresent = false;
		}
		Fade(Notice, Notice.bPresent && bNotices, DeltaTime);
	}
	Notices.RemoveAll([](const FNoticeElement& Notice) { return !Notice.bPresent && Notice.Alpha <= 0.f; });
}

void UPlayerHUDSubsystem::UpdateWidget(APlayerController& PC)
{
	const UPlayerHUDSettings* Settings = GetDefault<UPlayerHUDSettings>();
	if (!Settings->bShowHUD || !IsHUDShown())
	{
		// Asked for nothing on screen: not even an invisible widget.
		DropWidget();
		return;
	}
	const bool bNew = !Widget;
	if (bNew)
	{
		UClass* WidgetClass = Settings->WidgetClass.LoadSynchronous();
		Widget = CreateWidget<UPlayerHUDWidget>(&PC, WidgetClass ? WidgetClass : UPlayerHUDWidget::StaticClass());
		if (!Widget)
		{
			return;
		}
		Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
		Widget->AddToViewport(Settings->ZOrder);
	}
	if (bNew || bGathered)
	{
		Widget->RefreshContent(this);
	}
	Widget->RefreshOpacity(this);
}

void UPlayerHUDSubsystem::DropWidget()
{
	if (Widget)
	{
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
}

// ---- Preferences ----

void UPlayerHUDSubsystem::SavePreferences(bool bRebuild)
{
	GetMutableDefault<UPlayerHUDPreferences>()->SaveConfig();
	if (bRebuild)
	{
		DropWidget();
	}
}

void UPlayerHUDSubsystem::SetHUDShown(bool bShown)
{
	GetMutableDefault<UPlayerHUDPreferences>()->bShowHUD = bShown;
	SavePreferences(false);
}

bool UPlayerHUDSubsystem::IsHUDShown() const
{
	return GetDefault<UPlayerHUDPreferences>()->bShowHUD;
}

void UPlayerHUDSubsystem::SetElementMode(FName Element, EHUDVisibility Mode)
{
	if (!Element.IsNone())
	{
		GetMutableDefault<UPlayerHUDPreferences>()->ElementModes.Add(Element, Mode);
		SavePreferences(false);
	}
}

EHUDVisibility UPlayerHUDSubsystem::GetElementMode(FName Element) const
{
	if (const EHUDVisibility* Chosen = GetDefault<UPlayerHUDPreferences>()->ElementModes.Find(Element))
	{
		return *Chosen;
	}
	const EHUDVisibility* Default = GetDefault<UPlayerHUDSettings>()->ElementModes.Find(Element);
	return Default ? *Default : EHUDVisibility::Auto;
}

void UPlayerHUDSubsystem::SetHUDScale(float Scale)
{
	GetMutableDefault<UPlayerHUDPreferences>()->Scale = FMath::Clamp(Scale, 0.7f, 2.f);
	SavePreferences(true);
}

void UPlayerHUDSubsystem::SetHUDOpacity(float Opacity)
{
	GetMutableDefault<UPlayerHUDPreferences>()->Opacity = FMath::Clamp(Opacity, 0.2f, 1.f);
	SavePreferences(false);
}

void UPlayerHUDSubsystem::SetTextBackground(bool bBackground)
{
	GetMutableDefault<UPlayerHUDPreferences>()->bTextBackground = bBackground;
	SavePreferences(true);
}

void UPlayerHUDSubsystem::SetAlertMarks(bool bMarks)
{
	GetMutableDefault<UPlayerHUDPreferences>()->bAlertMarks = bMarks;
	SavePreferences(true);
}

void UPlayerHUDSubsystem::ResetPreferences()
{
	UPlayerHUDPreferences* Preferences = GetMutableDefault<UPlayerHUDPreferences>();
	Preferences->bShowHUD = true;
	Preferences->Scale = 1.f;
	Preferences->Opacity = 1.f;
	Preferences->bTextBackground = false;
	Preferences->bAlertMarks = false;
	Preferences->ElementModes.Reset();
	SavePreferences(true);
}

// ---- For the widget ----

TArray<FHUDGauge> UPlayerHUDSubsystem::GetGauges(EHUDSide Side) const
{
	TArray<FHUDGauge> Out;
	for (const FGaugeElement& Gauge : Gauges)
	{
		if (Gauge.Data.Side == Side)
		{
			Out.Add(Gauge.Data);
		}
	}
	Out.Sort([](const FHUDGauge& A, const FHUDGauge& B) { return A.Order != B.Order ? A.Order < B.Order : A.Id.LexicalLess(B.Id); });
	return Out;
}

TArray<FHUDNotice> UPlayerHUDSubsystem::GetNotices() const
{
	TArray<FHUDNotice> Out;
	for (const FNoticeElement& Notice : Notices)
	{
		Out.Add(Notice.Data);
	}
	return Out;
}

float UPlayerHUDSubsystem::GetElementOpacity(FName Element) const
{
	if (Element == HUDElement::Weapon)
	{
		return Weapon.Alpha * MasterAlpha;
	}
	if (Element == HUDElement::Objective)
	{
		return Objective.Alpha * MasterAlpha;
	}
	if (Element == HUDElement::Prompt)
	{
		return Prompt.Alpha * MasterAlpha;
	}
	if (Element == HUDElement::Radio)
	{
		return Radio.Alpha * MasterAlpha;
	}
	const FGaugeElement* Gauge = Gauges.FindByPredicate([Element](const FGaugeElement& Other) { return Other.Data.Id == Element; });
	return Gauge ? Gauge->Alpha * MasterAlpha * (Gauge->Data.bActive ? 1.f : 0.6f) : 0.f;
}

float UPlayerHUDSubsystem::GetNoticeOpacity(FName Id) const
{
	const FNoticeElement* Notice = Notices.FindByPredicate([Id](const FNoticeElement& Other) { return Other.Data.Id == Id; });
	return Notice ? Notice->Alpha * MasterAlpha : 0.f;
}

float UPlayerHUDSubsystem::GetHurt() const
{
	// Not tied to the rest: a bite in the back at a terminal must be felt.
	return GetElementMode(HUDElement::Hurt) == EHUDVisibility::Never ? 0.f : Hurt;
}

// ---- Tests ----

void UPlayerHUDSubsystem::SetDemo(bool bInDemo)
{
	bDemo = bInDemo;
	CheckUntil = bDemo ? Now() + 3600.0 : 0.0;
}

void UPlayerHUDSubsystem::FillDemo()
{
	const auto Text = [](const TCHAR* String) { return FText::FromString(String); };
	const float Wave = 0.5f + 0.5f * FMath::Sin(static_cast<float>(Now()) * 0.4f);
	const EHUDAlert Alert = Wave < 0.15f ? EHUDAlert::Critical : (Wave < 0.35f ? EHUDAlert::Low : EHUDAlert::Normal);

	FHUDGauge Gauge;
	Gauge.Id = TEXT("Health");
	Gauge.Label = Text(TEXT("Health"));
	Gauge.Ratio = Wave;
	Gauge.Alert = Alert;
	Gauge.Value = Alert == EHUDAlert::Normal ? FText::GetEmpty() : Text(TEXT("Wounded"));
	SetGauge(Gauge);
	Gauge.Id = TEXT("Hunger");
	Gauge.Label = Text(TEXT("Food"));
	Gauge.Ratio = 0.45f;
	Gauge.Alert = EHUDAlert::Low;
	Gauge.Value = Text(TEXT("Hungry"));
	Gauge.Order = 1;
	SetGauge(Gauge);
	Gauge = FHUDGauge();
	Gauge.Id = TEXT("Flashlight");
	Gauge.Label = Text(TEXT("Lamp"));
	Gauge.Ratio = 1.f - Wave;
	Gauge.Side = EHUDSide::Gear;
	SetGauge(Gauge);

	FHUDWeapon Demo;
	Demo.Name = Text(TEXT("Service pistol"));
	Demo.Ammo = Text(TEXT("4"));
	Demo.Reserve = Text(TEXT("11"));
	Demo.Condition = 0.35f;
	Demo.Status = Text(TEXT("Worn"));
	Demo.Alert = EHUDAlert::Low;
	SetWeapon(Demo);

	FHUDObjective Mission;
	Mission.Title = Text(TEXT("Substation B is dark"));
	Mission.Status = Text(TEXT("Little time left"));
	Mission.Alert = EHUDAlert::Low;
	FHUDObjectiveLine Step;
	Step.Text = Text(TEXT("Cut the main breaker"));
	Step.bDone = true;
	Mission.Lines.Add(Step);
	Step.Text = Text(TEXT("Rearm the relay"));
	Step.bDone = false;
	Mission.Lines.Add(Step);
	Mission.Details.Add(Text(TEXT("Parts: 2 fuses")));
	SetObjective(Mission);

	FHUDPrompt Look;
	Look.Text = Text(TEXT("Rearm the relay"));
	Look.Key = Text(TEXT("E"));
	SetPrompt(Look);
	FHUDProgress Work;
	Work.Id = TEXT("Demo");
	Work.Label = Text(TEXT("Repair"));
	Work.Ratio = Wave;
	SetProgress(Work);

	TArray<FHUDRadioLine> Log;
	FHUDRadioLine Line;
	Line.Speaker = Text(TEXT("Mara"));
	Line.SpeakerColor = FLinearColor(0.5f, 0.8f, 1.f);
	Line.Text = Text(TEXT("I can hear something in the ducts."));
	Log.Add(Line);
	Line.Speaker = Text(TEXT("MERIDIAN"));
	Line.SpeakerColor = FLinearColor(0.6f, 1.f, 0.8f);
	Line.Text = Text(TEXT("Substation B no longer answers."));
	Log.Add(Line);
	SetRadioLog(Log);

	FHUDNotice Advice;
	Advice.Id = TEXT("Demo");
	Advice.Text = Text(TEXT("Hold the lamp on it: it does not move in the light."));
	ShowNotice(Advice, 0.5f);
}

TArray<FString> UPlayerHUDSubsystem::Describe() const
{
	const UPlayerHUDPreferences* Preferences = GetDefault<UPlayerHUDPreferences>();
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	TArray<FString> Out;
	Out.Add(FString::Printf(TEXT("HUD %s | scale %.2f | opacity %.2f | plates %s | pawn %s"), !IsHUDShown() ? TEXT("off") : (PC && ComputeHidden(*PC) ? TEXT("hidden now") : TEXT("on")),
		Preferences->Scale, Preferences->Opacity, Preferences->bTextBackground ? TEXT("on") : TEXT("off"), *GetNameSafe(LastPawn.Get())));
	for (const FName& Source : HiddenBy)
	{
		Out.Add(FString::Printf(TEXT("hidden by %s"), *Source.ToString()));
	}
	for (const int32 Index : HiddenByEvents)
	{
		const TArray<FHUDHideBetween>& Pairs = GetDefault<UPlayerHUDSettings>()->HideBetween;
		Out.Add(FString::Printf(TEXT("hidden since %s"), Pairs.IsValidIndex(Index) ? *Pairs[Index].Start.ToString() : TEXT("?")));
	}
	const auto Line = [this, &Out](FName Id, const FFade& Element, const FString& What)
	{
		const EHUDVisibility Mode = GetElementMode(Id);
		Out.Add(FString::Printf(TEXT("%s | %s | %s | %s"), *Id.ToString(), Element.bPresent ? TEXT("fed") : TEXT("nobody feeds it"),
			Mode == EHUDVisibility::Always ? TEXT("always") : (Mode == EHUDVisibility::Never ? TEXT("never") : TEXT("auto")), *What));
	};
	for (const FGaugeElement& Gauge : Gauges)
	{
		Line(Gauge.Data.Id, Gauge, FString::Printf(TEXT("%.0f%% %s"), Gauge.Data.Ratio * 100.f, *Gauge.Data.Value.ToString()));
	}
	Line(HUDElement::Weapon, Weapon, Weapon.Data.Name.ToString());
	Line(HUDElement::Objective, Objective, Objective.Data.Title.ToString());
	Line(HUDElement::Prompt, Prompt, Prompt.Data.Text.ToString());
	Line(HUDElement::Radio, Radio, FString::Printf(TEXT("%d line(s)"), Radio.Data.Num()));
	return Out;
}
