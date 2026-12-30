#include "PauseMenuOptions.h"

#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "PauseMenuKeys.h"
#include "PauseMenuSettings.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PauseMenuOptions"

namespace PauseMenuRowsPrivate
{
	static UGameUserSettings* GetVideo()
	{
		return GEngine ? GEngine->GetGameUserSettings() : nullptr;
	}

	/** One of the engine's quality groups. */
	struct FQualityGroup
	{
		FName Id;
		FText Label;
		int32 (UGameUserSettings::*Get)() const;
		void (UGameUserSettings::*Set)(int32);
	};

	/** The first step of the render resolution: 0 for the engine, which then chooses by itself. */
	constexpr float AutomaticScale = 45.f;

	static void ApplyQuality(UGameUserSettings& Video)
	{
		Video.ApplyNonResolutionSettings();
	}
}

void UPauseMenuOptions::Gather(FPauseMenuRows& Out)
{
	GatherControls(Out);
	GatherDisplay(Out);
	GatherQuality(Out);
	GatherSoundAndLanguage(Out);
}

void UPauseMenuOptions::GatherControls(FPauseMenuRows& Out)
{
	const UPauseMenuSettings* Settings = GetDefault<UPauseMenuSettings>();
	const FName Page = PauseMenuPage::Controls;
	if (Settings->MouseLookActions.Num() > 0 || Settings->StickLookActions.Num() > 0)
	{
		Out.AddPage(Page, GameText::Get(TEXT("PauseMenu.Page.Controls"), LOCTEXT("PageControls", "Mouse and stick")), 10);
	}
	if (Settings->MouseLookActions.Num() > 0)
	{
		Out.AddSlider(Page, TEXT("MouseSensitivity"), GameText::Get(TEXT("PauseMenu.MouseSensitivity"), LOCTEXT("MouseSensitivity", "Mouse sensitivity")),
			0.1f, 3.f, 0.05f, []() { return GetDefault<UPauseMenuPreferences>()->MouseSensitivity; }, [this](float Value) { SetMouseSensitivity(Value); }, 1.f);
		Out.AddToggle(Page, TEXT("InvertMouse"), GameText::Get(TEXT("PauseMenu.InvertMouse"), LOCTEXT("InvertMouse", "Invert the mouse up and down")),
			[]() { return GetDefault<UPauseMenuPreferences>()->bInvertMouse; }, [this](bool bValue) { SetInvertMouse(bValue); }, false);
	}
	if (Settings->StickLookActions.Num() > 0)
	{
		Out.AddSlider(Page, TEXT("StickSensitivity"), GameText::Get(TEXT("PauseMenu.StickSensitivity"), LOCTEXT("StickSensitivity", "Stick sensitivity")),
			0.1f, 3.f, 0.05f, []() { return GetDefault<UPauseMenuPreferences>()->StickSensitivity; }, [this](float Value) { SetStickSensitivity(Value); }, 1.f);
		Out.AddToggle(Page, TEXT("InvertStick"), GameText::Get(TEXT("PauseMenu.InvertStick"), LOCTEXT("InvertStick", "Invert the stick up and down")),
			[]() { return GetDefault<UPauseMenuPreferences>()->bInvertStick; }, [this](bool bValue) { SetInvertStick(bValue); }, false);
	}

	if (!Keys || Keys->GetRows().Num() == 0)
	{
		return;
	}
	Out.AddPage(PauseMenuPage::Keys, GameText::Get(TEXT("PauseMenu.Page.Keys"), LOCTEXT("PageKeys", "Keys")), 20);
	const FText Help = GameText::Get(TEXT("PauseMenu.Keys.Help"), LOCTEXT("KeysHelp", "Choose the action, then press its new key. A key already taken is swapped."));
	for (const bool bGamepad : { false, true })
	{
		bool bHeading = false;
		for (const FPauseMenuKeyRow& Row : Keys->GetRows())
		{
			if (Row.Default.IsGamepadKey() != bGamepad)
			{
				continue;
			}
			if (!bHeading)
			{
				bHeading = true;
				Out.AddHeading(PauseMenuPage::Keys, bGamepad
					? GameText::Get(TEXT("PauseMenu.Keys.Gamepad"), LOCTEXT("KeysGamepad", "Gamepad"))
					: GameText::Get(TEXT("PauseMenu.Keys.Keyboard"), LOCTEXT("KeysKeyboard", "Keyboard and mouse")));
			}
			const FString Id = Row.Id;
			FPauseMenuRow& Added = Out.AddKey(PauseMenuPage::Keys, FName(*Id), Row.Label, bGamepad,
				[this, Id]()
				{
					const FPauseMenuKeyRow* Found = Keys ? Keys->Find(Id) : nullptr;
					return Found ? Found->Current : FKey();
				},
				[this, Id](const FKey& Key) { return Keys ? Keys->SetKey(Id, Key) : FText::GetEmpty(); });
			Added.Help = Help;
			Added.HeldKey = Row.HeldKey;
			if (&Row == &Keys->GetRows()[0])
			{
				Added.Reset = [this]() { if (Keys) { Keys->ResetAll(); } }; // once for all of them
			}
		}
	}
}

void UPauseMenuOptions::GatherDisplay(FPauseMenuRows& Out)
{
	using namespace PauseMenuRowsPrivate;
	const UPauseMenuSettings* Settings = GetDefault<UPauseMenuSettings>();
	const FName Page = PauseMenuPage::Display;
	Out.AddPage(Page, GameText::Get(TEXT("PauseMenu.Page.Display"), LOCTEXT("PageDisplay", "Display")), 30);

	if (PlayerCamera.IsValid())
	{
		FPauseMenuRow& View = Out.AddSlider(Page, TEXT("FieldOfView"), GameText::Get(TEXT("PauseMenu.FieldOfView"), LOCTEXT("FieldOfView", "Field of view")),
			Settings->MinFieldOfView, Settings->MaxFieldOfView, 1.f, [this]() { return GetFieldOfView(); }, [this](float Value) { SetFieldOfView(Value); }, 0.f);
		View.Format = [](float Value) { return FText::FromString(FString::Printf(TEXT("%d°"), FMath::RoundToInt(Value))); };
		View.Help = GameText::Get(TEXT("PauseMenu.FieldOfView.Help"), LOCTEXT("FieldOfViewHelp", "Wider shows more on the sides. Try a wider view if the game makes you feel sick."));
	}

	FPauseMenuRow& Light = Out.AddSlider(Page, TEXT("Brightness"), GameText::Get(TEXT("PauseMenu.Brightness"), LOCTEXT("Brightness", "Brightness")),
		1.6f, 2.8f, 0.05f, []() { return GetDefault<UPauseMenuPreferences>()->Brightness; }, [this](float Value) { SetBrightness(Value); }, 2.2f);
	Light.Format = [](float Value) { return FText::FromString(FString::Printf(TEXT("%d"), FMath::RoundToInt((Value - 1.6f) / 1.2f * 100.f))); };
	Light.Help = GameText::Get(TEXT("PauseMenu.Brightness.Help"), LOCTEXT("BrightnessHelp", "50 is how the game was made. Dark places are meant to need the lamp."));

	UGameUserSettings* Video = GetVideo();
	if (!Video)
	{
		return;
	}
	const FText EditorHelp = GameText::Get(TEXT("PauseMenu.Video.Editor"), LOCTEXT("VideoEditor", "Not in the editor: only in the packaged or standalone game."));

	FPauseMenuRow& Mode = Out.AddChoice(Page, TEXT("WindowMode"), GameText::Get(TEXT("PauseMenu.WindowMode"), LOCTEXT("WindowMode", "Window")),
		{
			GameText::Get(TEXT("PauseMenu.WindowMode.Fullscreen"), LOCTEXT("Fullscreen", "Fullscreen")),
			GameText::Get(TEXT("PauseMenu.WindowMode.Borderless"), LOCTEXT("Borderless", "Borderless")),
			GameText::Get(TEXT("PauseMenu.WindowMode.Windowed"), LOCTEXT("Windowed", "Windowed"))
		},
		[Video]() { return static_cast<int32>(Video->GetFullscreenMode()); },
		[Video](int32 Value) { Video->SetFullscreenMode(EWindowMode::ConvertIntToWindowMode(Value)); }, 1);
	Mode.Reset = nullptr;
	Mode.bEnabled = !GIsEditor;
	Mode.Help = GIsEditor ? EditorHelp : FText::GetEmpty();

	TArray<FIntPoint> Sizes;
	UKismetSystemLibrary::GetSupportedFullscreenResolutions(Sizes);
	const FIntPoint Now = Video->GetScreenResolution();
	if (!Sizes.Contains(Now))
	{
		Sizes.Add(Now);
	}
	Sizes.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X != B.X ? A.X < B.X : A.Y < B.Y; });
	TArray<FText> Names;
	for (const FIntPoint& Size : Sizes)
	{
		Names.Add(FText::FromString(FString::Printf(TEXT("%d x %d"), Size.X, Size.Y)));
	}
	FPauseMenuRow& Resolution = Out.AddChoice(Page, TEXT("Resolution"), GameText::Get(TEXT("PauseMenu.Resolution"), LOCTEXT("Resolution", "Resolution")), Names,
		[Video, Sizes]() { return Sizes.IndexOfByKey(Video->GetScreenResolution()); },
		[Video, Sizes](int32 Value) { if (Sizes.IsValidIndex(Value)) { Video->SetScreenResolution(Sizes[Value]); } }, 0);
	Resolution.Reset = nullptr;
	// Borderless always takes the size of the desktop.
	Resolution.bEnabled = !GIsEditor && Video->GetFullscreenMode() != EWindowMode::WindowedFullscreen;
	Resolution.Help = GIsEditor ? EditorHelp : FText::GetEmpty();

	FPauseMenuRow& Apply = Out.AddAction(Page, TEXT("ApplyVideo"), GameText::Get(TEXT("PauseMenu.ApplyVideo"), LOCTEXT("ApplyVideo", "Apply the window and the resolution")),
		[Video]() { Video->ApplyResolutionSettings(/*bCheckForCommandLineOverrides*/ false); });
	Apply.OpensPage = PauseMenuPage::KeepVideo;
	Apply.bEnabled = !GIsEditor && (Video->IsScreenResolutionDirty() || Video->IsFullscreenModeDirty());

	Out.AddToggle(Page, TEXT("VSync"), GameText::Get(TEXT("PauseMenu.VSync"), LOCTEXT("VSync", "Vertical sync")),
		[Video]() { return Video->IsVSyncEnabled(); },
		[Video](bool bValue) { Video->SetVSyncEnabled(bValue); ApplyQuality(*Video); }, false)
		.Help = GameText::Get(TEXT("PauseMenu.VSync.Help"), LOCTEXT("VSyncHelp", "Removes the tearing of the picture, with a little more delay."));

	const TArray<int32> Limits = { 30, 60, 90, 120, 144, 0 };
	TArray<FText> LimitNames;
	for (const int32 Limit : Limits)
	{
		LimitNames.Add(Limit > 0 ? FText::AsNumber(Limit) : GameText::Get(TEXT("PauseMenu.FrameLimit.None"), LOCTEXT("NoLimit", "None")));
	}
	Out.AddChoice(Page, TEXT("FrameLimit"), GameText::Get(TEXT("PauseMenu.FrameLimit"), LOCTEXT("FrameLimit", "Frames per second limit")), LimitNames,
		[Video, Limits]() { return Limits.IndexOfByKey(FMath::RoundToInt(Video->GetFrameRateLimit())); },
		[Video, Limits](int32 Value)
		{
			if (Limits.IsValidIndex(Value))
			{
				Video->SetFrameRateLimit(static_cast<float>(Limits[Value]));
				ApplyQuality(*Video);
			}
		}, Limits.Num() - 1);
}

void UPauseMenuOptions::GatherQuality(FPauseMenuRows& Out)
{
	using namespace PauseMenuRowsPrivate;
	UGameUserSettings* Video = GetVideo();
	if (!Video)
	{
		return;
	}
	const FName Page = PauseMenuPage::Quality;
	Out.AddPage(Page, GameText::Get(TEXT("PauseMenu.Page.Quality"), LOCTEXT("PageQuality", "Graphics quality")), 40);

	const TArray<FText> Levels = {
		GameText::Get(TEXT("PauseMenu.Quality.Low"), LOCTEXT("Low", "Low")),
		GameText::Get(TEXT("PauseMenu.Quality.Medium"), LOCTEXT("Medium", "Medium")),
		GameText::Get(TEXT("PauseMenu.Quality.High"), LOCTEXT("High", "High")),
		GameText::Get(TEXT("PauseMenu.Quality.Epic"), LOCTEXT("Epic", "Very high")),
		GameText::Get(TEXT("PauseMenu.Quality.Cinematic"), LOCTEXT("Cinematic", "Maximum"))
	};
	constexpr int32 Usual = 3;

	Out.AddChoice(Page, TEXT("Overall"), GameText::Get(TEXT("PauseMenu.Quality.Overall"), LOCTEXT("Overall", "Everything")), Levels,
		[Video]() { return Video->GetOverallScalabilityLevel(); },
		[Video](int32 Value)
		{
			// The overall level also moves the render resolution, which has its own row.
			const float Scale = Video->GetResolutionScaleNormalized();
			Video->SetOverallScalabilityLevel(Value);
			Video->SetResolutionScaleNormalized(Scale);
			ApplyQuality(*Video);
		}, Usual)
		.Help = GameText::Get(TEXT("PauseMenu.Quality.Overall.Help"), LOCTEXT("OverallHelp", "Lower it if the game is not smooth. Each group can then be changed on its own."));

	FPauseMenuRow& Scale = Out.AddSlider(Page, TEXT("RenderScale"), GameText::Get(TEXT("PauseMenu.RenderScale"), LOCTEXT("RenderScale", "Render resolution")),
		AutomaticScale, 100.f, 5.f,
		[Video]()
		{
			float Normalized = 0.f;
			float Value = 100.f;
			float Least = 0.f;
			float Most = 100.f;
			Video->GetResolutionScaleInformationEx(Normalized, Value, Least, Most);
			return Value > 0.f ? Value : AutomaticScale;
		},
		[Video](float Value) { Video->SetResolutionScaleValueEx(Value < 50.f ? 0.f : Value); ApplyQuality(*Video); }, AutomaticScale);
	Scale.Format = [](float Value)
	{
		return Value < 50.f
			? GameText::Get(TEXT("PauseMenu.RenderScale.Auto"), LOCTEXT("RenderScaleAuto", "Automatic"))
			: FText::FromString(FString::Printf(TEXT("%d %%"), FMath::RoundToInt(Value)));
	};
	Scale.Help = GameText::Get(TEXT("PauseMenu.RenderScale.Help"), LOCTEXT("RenderScaleHelp", "What gains the most speed. The picture is then enlarged to the size of the screen."));

	const TArray<FQualityGroup> Groups = {
		{ TEXT("Shadows"), GameText::Get(TEXT("PauseMenu.Quality.Shadows"), LOCTEXT("Shadows", "Shadows")), &UGameUserSettings::GetShadowQuality, &UGameUserSettings::SetShadowQuality },
		{ TEXT("Light"), GameText::Get(TEXT("PauseMenu.Quality.Light"), LOCTEXT("Light", "Bounced light")), &UGameUserSettings::GetGlobalIlluminationQuality, &UGameUserSettings::SetGlobalIlluminationQuality },
		{ TEXT("Reflections"), GameText::Get(TEXT("PauseMenu.Quality.Reflections"), LOCTEXT("Reflections", "Reflections")), &UGameUserSettings::GetReflectionQuality, &UGameUserSettings::SetReflectionQuality },
		{ TEXT("Textures"), GameText::Get(TEXT("PauseMenu.Quality.Textures"), LOCTEXT("Textures", "Textures")), &UGameUserSettings::GetTextureQuality, &UGameUserSettings::SetTextureQuality },
		{ TEXT("Effects"), GameText::Get(TEXT("PauseMenu.Quality.Effects"), LOCTEXT("Effects", "Smoke, sparks, particles")), &UGameUserSettings::GetVisualEffectQuality, &UGameUserSettings::SetVisualEffectQuality },
		{ TEXT("Post"), GameText::Get(TEXT("PauseMenu.Quality.Post"), LOCTEXT("Post", "Blur, bloom, picture effects")), &UGameUserSettings::GetPostProcessingQuality, &UGameUserSettings::SetPostProcessingQuality },
		{ TEXT("Distance"), GameText::Get(TEXT("PauseMenu.Quality.Distance"), LOCTEXT("Distance", "View distance")), &UGameUserSettings::GetViewDistanceQuality, &UGameUserSettings::SetViewDistanceQuality },
		{ TEXT("Edges"), GameText::Get(TEXT("PauseMenu.Quality.Edges"), LOCTEXT("Edges", "Smooth edges")), &UGameUserSettings::GetAntiAliasingQuality, &UGameUserSettings::SetAntiAliasingQuality }
	};
	Out.AddHeading(Page, GameText::Get(TEXT("PauseMenu.Quality.Details"), LOCTEXT("Details", "Group by group")));
	for (const FQualityGroup& Group : Groups)
	{
		Out.AddChoice(Page, Group.Id, Group.Label, Levels,
			[Video, Get = Group.Get]() { return (Video->*Get)(); },
			[Video, Set = Group.Set](int32 Value) { (Video->*Set)(Value); ApplyQuality(*Video); }, Usual);
	}
}

void UPauseMenuOptions::GatherSoundAndLanguage(FPauseMenuRows& Out)
{
	const UPauseMenuSettings* Settings = GetDefault<UPauseMenuSettings>();
	const FName Sound = PauseMenuPage::Sound;
	if (Settings->Volumes.Num() > 0)
	{
		Out.AddPage(Sound, GameText::Get(TEXT("PauseMenu.Page.Sound"), LOCTEXT("PageSound", "Sound")), 50);
		Out.AddSlider(Sound, TEXT("Master"), GameText::Get(TEXT("PauseMenu.Volume.Master"), LOCTEXT("Master", "Overall volume")), 0.f, 1.f, 0.05f,
			[]() { return GetDefault<UPauseMenuPreferences>()->MasterVolume; }, [this](float Value) { SetMasterVolume(Value); }, 1.f);
	}
	for (const FPauseMenuVolume& Volume : Settings->Volumes)
	{
		const bool bLoads = Volume.Classes.ContainsByPredicate([](const TSoftObjectPtr<USoundClass>& Soft) { return !Soft.IsNull() && Soft.LoadSynchronous() != nullptr; });
		if (bLoads)
		{
			const FName Id = Volume.Id;
			Out.AddSlider(Sound, Id, GameText::Get(FName(*(TEXT("PauseMenu.Volume.") + Id.ToString())), FText::FromName(Id)), 0.f, 1.f, 0.05f,
				[this, Id]() { return GetVolume(Id); }, [this, Id](float Value) { SetVolume(Id, Value); }, 1.f);
		}
	}

	if (Settings->Languages.Num() < 2)
	{
		return;
	}
	Out.AddPage(PauseMenuPage::Language, GameText::Get(TEXT("PauseMenu.Page.Language"), LOCTEXT("PageLanguage", "Language")), 70);
	TArray<FText> Names;
	for (const FPauseMenuLanguage& Language : Settings->Languages)
	{
		Names.Add(Language.Name);
	}
	Out.AddChoice(PauseMenuPage::Language, TEXT("Language"), GameText::Get(TEXT("PauseMenu.Language"), LOCTEXT("Language", "Language")), Names,
		[this]()
		{
			const TArray<FPauseMenuLanguage>& Languages = GetDefault<UPauseMenuSettings>()->Languages;
			const FPauseMenuLanguage* Now = GetLanguage();
			return Now ? static_cast<int32>(Now - Languages.GetData()) : 0;
		},
		[this](int32 Value)
		{
			const TArray<FPauseMenuLanguage>& Languages = GetDefault<UPauseMenuSettings>()->Languages;
			if (Languages.IsValidIndex(Value))
			{
				SetLanguage(Languages[Value].Culture);
			}
		}, 0)
		.Help = GameText::Get(TEXT("PauseMenu.Language.Help"), LOCTEXT("LanguageHelp", "Some texts only change the next time they are written."));
}

void UPauseMenuOptions::ForgetPendingVideo()
{
	UGameUserSettings* Video = PauseMenuRowsPrivate::GetVideo();
	if (Video && !GIsEditor && (Video->IsScreenResolutionDirty() || Video->IsFullscreenModeDirty()))
	{
		Video->SetScreenResolution(Video->GetLastConfirmedScreenResolution());
		Video->SetFullscreenMode(Video->GetLastConfirmedFullscreenMode());
	}
}

void UPauseMenuOptions::SettleVideo(bool bKeep)
{
	if (UGameUserSettings* Video = PauseMenuRowsPrivate::GetVideo())
	{
		if (bKeep)
		{
			Video->ConfirmVideoMode();
		}
		else
		{
			Video->RevertVideoMode();
			Video->ApplyResolutionSettings(/*bCheckForCommandLineOverrides*/ false);
		}
		Video->SaveSettings();
	}
}

#undef LOCTEXT_NAMESPACE
