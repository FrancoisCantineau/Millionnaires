#include "PauseMenuOptions.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/TextLocalizationManager.h"
#include "Kismet/GameplayStatics.h"
#include "PauseMenuKeys.h"
#include "PauseMenuLookModifier.h"
#include "PauseMenuSettings.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
#include "Text/GameTextSettings.h"

DEFINE_LOG_CATEGORY_STATIC(LogPauseMenuOptions, Log, All);

void UPauseMenuOptions::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	OriginalGamma = GEngine ? GEngine->DisplayGamma : 2.2f;
	const UPauseMenuPreferences* Preferences = GetDefault<UPauseMenuPreferences>();
	// Before the first player exists: the input system copies the actions when it first uses them.
	AddLookModifiers();
	Keys = NewObject<UPauseMenuKeys>(this);
	Keys->Start();
	ApplyBrightness(Preferences->Brightness);
	ApplyLanguage();
}

void UPauseMenuOptions::Deinitialize()
{
	// The assets and the engine outlive the game in the editor: everything goes back as it was.
	RemoveLookModifiers();
	if (Keys)
	{
		Keys->Stop();
		Keys = nullptr;
	}
	ApplyToCamera(nullptr);
	ApplyBrightness(OriginalGamma);
	GameText::UseOverrides(true);
#if WITH_EDITOR
	if (GIsEditor)
	{
		FTextLocalizationManager::Get().DisableGameLocalizationPreview();
	}
#endif
	if (VolumeMix && GetWorld())
	{
		UGameplayStatics::PopSoundMixModifier(this, VolumeMix);
	}
	VolumeMix = nullptr;
	Super::Deinitialize();
}

void UPauseMenuOptions::Save()
{
	GetMutableDefault<UPauseMenuPreferences>()->SaveConfig();
	// In the editor the engine settings are those of the editor window.
	if (UGameUserSettings* Video = GEngine && !GIsEditor ? GEngine->GetGameUserSettings() : nullptr)
	{
		Video->SaveSettings();
	}
}

// ---- Controls ----

void UPauseMenuOptions::AddLookModifiers()
{
	const UPauseMenuSettings* Settings = GetDefault<UPauseMenuSettings>();
	const auto AddTo = [this](const TArray<TSoftObjectPtr<UInputAction>>& Actions, bool bStick)
	{
		for (const TSoftObjectPtr<UInputAction>& Soft : Actions)
		{
			UInputAction* Action = Soft.IsNull() ? nullptr : Soft.LoadSynchronous();
			if (!Action || LookActions.Contains(Action))
			{
				continue;
			}
			UPauseMenuLookModifier* Modifier = NewObject<UPauseMenuLookModifier>(this);
			Modifier->bStick = bStick;
			Action->Modifiers.Add(Modifier);
			LookActions.Add(Action);
			LookModifiers.Add(Modifier);
		}
	};
	AddTo(Settings->MouseLookActions, false);
	AddTo(Settings->StickLookActions, true);
}

void UPauseMenuOptions::RemoveLookModifiers()
{
	for (int32 Index = 0; Index < LookActions.Num(); ++Index)
	{
		if (UInputAction* Action = LookActions[Index])
		{
			UInputModifier* Modifier = LookModifiers[Index].Get();
			Action->Modifiers.RemoveAll([Modifier](const TObjectPtr<UInputModifier>& Other) { return Other.Get() == Modifier; });
		}
	}
	LookActions.Reset();
	LookModifiers.Reset();
}

void UPauseMenuOptions::SetMouseSensitivity(float Sensitivity)
{
	GetMutableDefault<UPauseMenuPreferences>()->MouseSensitivity = FMath::Clamp(Sensitivity, 0.1f, 5.f);
}

void UPauseMenuOptions::SetStickSensitivity(float Sensitivity)
{
	GetMutableDefault<UPauseMenuPreferences>()->StickSensitivity = FMath::Clamp(Sensitivity, 0.1f, 5.f);
}

void UPauseMenuOptions::SetInvertMouse(bool bInvert)
{
	GetMutableDefault<UPauseMenuPreferences>()->bInvertMouse = bInvert;
}

void UPauseMenuOptions::SetInvertStick(bool bInvert)
{
	GetMutableDefault<UPauseMenuPreferences>()->bInvertStick = bInvert;
}

// ---- View ----

void UPauseMenuOptions::ApplyToCamera(UCameraComponent* Camera)
{
	if (PlayerCamera.Get() != Camera)
	{
		if (UCameraComponent* Old = PlayerCamera.Get())
		{
			Old->SetFieldOfView(CameraFieldOfView);
		}
		PlayerCamera = Camera;
		if (Camera)
		{
			CameraFieldOfView = Camera->FieldOfView;
		}
	}
	const float Chosen = GetDefault<UPauseMenuPreferences>()->FieldOfView;
	if (Camera)
	{
		Camera->SetFieldOfView(Chosen > 0.f ? Chosen : CameraFieldOfView);
	}
}

void UPauseMenuOptions::SetFieldOfView(float Degrees)
{
	const UPauseMenuSettings* Settings = GetDefault<UPauseMenuSettings>();
	GetMutableDefault<UPauseMenuPreferences>()->FieldOfView = Degrees > 0.f ? FMath::Clamp(Degrees, Settings->MinFieldOfView, Settings->MaxFieldOfView) : 0.f;
	ApplyToCamera(PlayerCamera.Get());
	// The camera does not move while the game is paused: the player must see the change.
	const APlayerController* Player = GetGameInstance()->GetFirstLocalPlayerController();
	if (Player && Player->PlayerCameraManager && UGameplayStatics::IsGamePaused(Player))
	{
		Player->PlayerCameraManager->UpdateCamera(0.f);
	}
}

float UPauseMenuOptions::GetFieldOfView() const
{
	const float Chosen = GetDefault<UPauseMenuPreferences>()->FieldOfView;
	return Chosen > 0.f ? Chosen : CameraFieldOfView;
}

void UPauseMenuOptions::ApplyBrightness(float Gamma) const
{
	if (GEngine)
	{
		GEngine->DisplayGamma = FMath::Clamp(Gamma, 1.4f, 3.f);
	}
}

void UPauseMenuOptions::SetBrightness(float Gamma)
{
	GetMutableDefault<UPauseMenuPreferences>()->Brightness = FMath::Clamp(Gamma, 1.4f, 3.f);
	ApplyBrightness(Gamma);
}

// ---- Sound ----

void UPauseMenuOptions::ApplyToWorld()
{
	// Changing level empties the mixes of the audio device.
	if (!VolumeMix)
	{
		VolumeMix = NewObject<USoundMix>(this);
		VolumeMix->FadeInTime = 0.f;
		VolumeMix->FadeOutTime = 0.f;
	}
	else
	{
		UGameplayStatics::PopSoundMixModifier(this, VolumeMix);
	}
	ApplyVolumes();
	UGameplayStatics::PushSoundMixModifier(this, VolumeMix);
}

void UPauseMenuOptions::ApplyVolumes()
{
	if (!VolumeMix)
	{
		return; // no level yet
	}
	const float Master = GetDefault<UPauseMenuPreferences>()->MasterVolume;
	for (const FPauseMenuVolume& Volume : GetDefault<UPauseMenuSettings>()->Volumes)
	{
		for (const TSoftObjectPtr<USoundClass>& Soft : Volume.Classes)
		{
			if (USoundClass* SoundClass = Soft.IsNull() ? nullptr : Soft.LoadSynchronous())
			{
				UGameplayStatics::SetSoundMixClassOverride(this, VolumeMix, SoundClass, Master * GetVolume(Volume.Id),
					/*Pitch*/ 1.f, /*FadeInTime*/ 0.f, /*bApplyToChildren*/ true);
			}
		}
	}
}

void UPauseMenuOptions::SetMasterVolume(float Volume)
{
	GetMutableDefault<UPauseMenuPreferences>()->MasterVolume = FMath::Clamp(Volume, 0.f, 1.f);
	ApplyVolumes();
}

void UPauseMenuOptions::SetVolume(FName Id, float Volume)
{
	GetMutableDefault<UPauseMenuPreferences>()->Volumes.Add(Id, FMath::Clamp(Volume, 0.f, 1.f));
	ApplyVolumes();
}

float UPauseMenuOptions::GetVolume(FName Id) const
{
	const float* Volume = GetDefault<UPauseMenuPreferences>()->Volumes.Find(Id);
	return Volume ? *Volume : 1.f;
}

// ---- Language ----

const FPauseMenuLanguage* UPauseMenuOptions::GetLanguage() const
{
	const TArray<FPauseMenuLanguage>& Languages = GetDefault<UPauseMenuSettings>()->Languages;
	const FString& Chosen = GetDefault<UPauseMenuPreferences>()->Language;
	const auto Find = [&Languages](const FString& Culture) { return Languages.FindByPredicate([&Culture](const FPauseMenuLanguage& Language) { return Language.Culture == Culture; }); };
	const FPauseMenuLanguage* Found = Find(Chosen);
	// Never chosen: the language of the player's system, when the game speaks it. The editor keeps the first one.
	if (!Found && !GIsEditor)
	{
		Found = Find(FInternationalization::Get().GetDefaultLanguage()->GetTwoLetterISOLanguageName());
	}
	return Found ? Found : (Languages.Num() > 0 ? &Languages[0] : nullptr);
}

void UPauseMenuOptions::ApplyLanguage() const
{
	const FPauseMenuLanguage* Language = GetLanguage();
	if (!Language)
	{
		return;
	}
	GameText::UseOverrides(Language->bUseGameTexts);
#if WITH_EDITOR
	// Changing the culture would translate the editor itself: only the texts of the game are.
	if (GIsEditor)
	{
		FTextLocalizationManager::Get().EnableGameLocalizationPreview(Language->Culture);
	}
#endif
	if (!GIsEditor && !Language->Culture.IsEmpty() && !FInternationalization::Get().SetCurrentLanguageAndLocale(Language->Culture))
	{
		UE_LOG(LogPauseMenuOptions, Warning, TEXT("Culture '%s' is not in this build (Project Settings > Packaging > Localizations to Package)."), *Language->Culture);
	}
}

void UPauseMenuOptions::SetLanguage(const FString& Culture)
{
	GetMutableDefault<UPauseMenuPreferences>()->Language = Culture;
	ApplyLanguage();
}
