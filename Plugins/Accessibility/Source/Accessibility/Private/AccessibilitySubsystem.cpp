#include "AccessibilitySubsystem.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "Comfort/PlayerComfort.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "HoldToToggle.h"
#include "Input/PlayerDevice.h"
#include "SteadyCameraModifiers.h"
#include "Text/GameTextSettings.h"

UAccessibilitySubsystem* UAccessibilitySubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UAccessibilitySubsystem>() : nullptr;
}

bool UAccessibilitySubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UAccessibilitySubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UAccessibilitySubsystem, STATGROUP_Tickables);
}

void UAccessibilitySubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	HoldToToggle = MakeShared<FHoldToToggle>();
	ForwardedInput::SetFilter(HoldToToggle.Get());
	DeviceHandle = PlayerDevice::OnChanged().AddUObject(this, &UAccessibilitySubsystem::ApplyHoldActions);
	ApplyHoldActions();
	ApplyColors();
	ApplyFlashes();
}

void UAccessibilitySubsystem::Deinitialize()
{
	PlayerDevice::OnChanged().Remove(DeviceHandle);
	if (HoldToToggle)
	{
		// In the editor, these three outlive the end of Play.
		ForwardedInput::ClearFilter(HoldToToggle.Get());
		HoldToToggle.Reset();
		PlayerComfort::SetFlashScale(1.f);
		if (GetDefault<UAccessibilityPreferences>()->ColorVision != EAccessibilityColorVision::Normal)
		{
			UWidgetBlueprintLibrary::SetColorVisionDeficiencyType(EColorVisionDeficiency::NormalVision, 0.f, false, false);
		}
	}
	Super::Deinitialize();
}

void UAccessibilitySubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* World = GetWorld();
	if (HoldToToggle && World)
	{
		HoldToToggle->Tick(World->GetTimeSeconds());
	}
	UpdateCamera();
}

void UAccessibilitySubsystem::Save() const
{
	GetMutableDefault<UAccessibilityPreferences>()->SaveConfig();
}

// ---- Colours ----

void UAccessibilitySubsystem::SetColorVision(EAccessibilityColorVision Type, float Strength)
{
	UAccessibilityPreferences* Preferences = GetMutableDefault<UAccessibilityPreferences>();
	Preferences->ColorVision = Type;
	Preferences->ColorStrength = FMath::Clamp(Strength, 0.f, 1.f);
	Save();
	ApplyColors();
}

void UAccessibilitySubsystem::ApplyColors() const
{
	const UAccessibilityPreferences* Preferences = GetDefault<UAccessibilityPreferences>();
	EColorVisionDeficiency Type = EColorVisionDeficiency::NormalVision;
	switch (Preferences->ColorVision)
	{
	case EAccessibilityColorVision::Deuteranope:
		Type = EColorVisionDeficiency::Deuteranope;
		break;
	case EAccessibilityColorVision::Protanope:
		Type = EColorVisionDeficiency::Protanope;
		break;
	case EAccessibilityColorVision::Tritanope:
		Type = EColorVisionDeficiency::Tritanope;
		break;
	default:
		break;
	}
	const bool bCorrect = Type != EColorVisionDeficiency::NormalVision;
	UWidgetBlueprintLibrary::SetColorVisionDeficiencyType(Type, bCorrect ? Preferences->ColorStrength : 0.f, bCorrect, /*ShowCorrectionWithDeficiency*/ false);
}

// ---- Camera ----

void UAccessibilitySubsystem::SetCameraShake(float Scale)
{
	GetMutableDefault<UAccessibilityPreferences>()->CameraShake = FMath::Clamp(Scale, 0.f, 1.f);
	Save();
}

void UAccessibilitySubsystem::UpdateCamera() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	APlayerCameraManager* Camera = PC && PC->IsLocalController() ? PC->PlayerCameraManager.Get() : nullptr;
	if (!Camera || GetDefault<UAccessibilityPreferences>()->CameraShake >= 1.f)
	{
		return; // once added, the modifiers change nothing at 1
	}
	if (!Camera->FindCameraModifierByClass(USteadyCameraAfter::StaticClass()))
	{
		USteadyCameraBefore* Before = Cast<USteadyCameraBefore>(Camera->AddNewCameraModifier(USteadyCameraBefore::StaticClass()));
		if (USteadyCameraAfter* After = Cast<USteadyCameraAfter>(Camera->AddNewCameraModifier(USteadyCameraAfter::StaticClass())))
		{
			After->Before = Before;
		}
	}
}

// ---- Flashes ----

void UAccessibilitySubsystem::SetReduceFlashes(bool bReduce)
{
	GetMutableDefault<UAccessibilityPreferences>()->bReduceFlashes = bReduce;
	Save();
	ApplyFlashes();
}

void UAccessibilitySubsystem::ApplyFlashes() const
{
	PlayerComfort::SetFlashScale(GetDefault<UAccessibilityPreferences>()->bReduceFlashes
		? GetDefault<UAccessibilitySettings>()->ReducedFlashScale : 1.f);
}

// ---- Sounds on screen ----

void UAccessibilitySubsystem::SetSoundCues(ESoundCueMode Mode)
{
	GetMutableDefault<UAccessibilityPreferences>()->SoundCues = Mode;
	Save();
}

void UAccessibilitySubsystem::SetSoundCueSize(float Size)
{
	GetMutableDefault<UAccessibilityPreferences>()->SoundCueSize = FMath::Clamp(Size, 0.7f, 2.f);
	Save();
}

// ---- Keys ----

TArray<FName> UAccessibilitySubsystem::GetHoldActions() const
{
	TArray<FName> Out;
	for (const FAccessibilityHoldAction& Action : GetDefault<UAccessibilitySettings>()->HoldActions)
	{
		if (FGameplayTag::RequestGameplayTag(Action.Action, /*ErrorIfNotFound*/ false).IsValid())
		{
			Out.Add(Action.Action);
		}
	}
	return Out;
}

FText UAccessibilitySubsystem::GetActionName(FName Action)
{
	FString Word = Action.ToString();
	int32 Dot = INDEX_NONE;
	if (Word.FindLastChar(TEXT('.'), Dot))
	{
		Word.RightChopInline(Dot + 1);
	}
	return GameText::Get(FName(*(TEXT("Accessibility.Action.") + Word)), FText::FromString(Word));
}

bool UAccessibilitySubsystem::IsPressOnce(FName Action) const
{
	return GetDefault<UAccessibilityPreferences>()->PressOnceActions.Contains(Action);
}

void UAccessibilitySubsystem::SetPressOnce(FName Action, bool bPressOnce)
{
	TArray<FName>& Chosen = GetMutableDefault<UAccessibilityPreferences>()->PressOnceActions;
	if (bPressOnce)
	{
		Chosen.AddUnique(Action);
	}
	else
	{
		Chosen.Remove(Action);
	}
	Save();
	ApplyHoldActions();
}

void UAccessibilitySubsystem::ApplyHoldActions()
{
	if (HoldToToggle)
	{
		HoldToToggle->SetActions(GetDefault<UAccessibilitySettings>()->HoldActions.FilterByPredicate(
			[this](const FAccessibilityHoldAction& Action)
			{
				return IsPressOnce(Action.Action) || (Action.bOnceWithGamepad && PlayerDevice::WantsPressOnce());
			}));
	}
}

TArray<FString> UAccessibilitySubsystem::Describe() const
{
	const UAccessibilityPreferences* Preferences = GetDefault<UAccessibilityPreferences>();
	TArray<FString> Lines;
	Lines.Add(FString::Printf(TEXT("colours: %s %.0f%%"), *UEnum::GetValueAsString(Preferences->ColorVision), Preferences->ColorStrength * 100.f));
	Lines.Add(FString::Printf(TEXT("camera shake: %.0f%%, flashes: %.0f%%"), Preferences->CameraShake * 100.f, PlayerComfort::GetFlashScale() * 100.f));
	Lines.Add(FString::Printf(TEXT("sounds on screen: %s, size %.0f%%"), *UEnum::GetValueAsString(Preferences->SoundCues), Preferences->SoundCueSize * 100.f));
	if (HoldToToggle)
	{
		Lines.Append(HoldToToggle->Describe());
	}
	return Lines;
}
