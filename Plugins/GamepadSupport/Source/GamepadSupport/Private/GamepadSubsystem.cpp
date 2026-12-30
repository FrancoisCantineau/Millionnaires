#include "GamepadSubsystem.h"

#include "Core/GameplayEventContext.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EnhancedActionKeyMapping.h"
#include "EnhancedInputSubsystems.h"
#include "Event/GameplayEventBus.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "GamepadInputProcessor.h"
#include "GamepadLookModifier.h"
#include "Input/HeldKeyTrigger.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/PackageName.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "Gamepad"

namespace GamepadPrivate
{
	struct FKeyNames
	{
		FKey Key;
		const TCHAR* Xbox;
		const TCHAR* PlayStation;
	};

	/** Written on the buttons: the same in every language. */
	static const TCHAR* FindName(const FKey& Key, EGamepadButtonStyle Style)
	{
		static const FKeyNames Names[] =
		{
			{ EKeys::Gamepad_FaceButton_Bottom, TEXT("A"), TEXT("\u00D7") },
			{ EKeys::Gamepad_FaceButton_Right, TEXT("B"), TEXT("\u25CB") },
			{ EKeys::Gamepad_FaceButton_Left, TEXT("X"), TEXT("\u25A1") },
			{ EKeys::Gamepad_FaceButton_Top, TEXT("Y"), TEXT("\u25B3") },
			{ EKeys::Gamepad_LeftShoulder, TEXT("LB"), TEXT("L1") },
			{ EKeys::Gamepad_RightShoulder, TEXT("RB"), TEXT("R1") },
			{ EKeys::Gamepad_LeftTrigger, TEXT("LT"), TEXT("L2") },
			{ EKeys::Gamepad_RightTrigger, TEXT("RT"), TEXT("R2") },
			{ EKeys::Gamepad_LeftThumbstick, TEXT("L3"), TEXT("L3") },
			{ EKeys::Gamepad_RightThumbstick, TEXT("R3"), TEXT("R3") },
			{ EKeys::Gamepad_Special_Left, TEXT("View"), TEXT("Create") },
			{ EKeys::Gamepad_Special_Right, TEXT("Menu"), TEXT("Options") },
		};
		for (const FKeyNames& Entry : Names)
		{
			if (Entry.Key == Key)
			{
				return Style == EGamepadButtonStyle::PlayStation ? Entry.PlayStation : Entry.Xbox;
			}
		}
		return nullptr;
	}

	/** Without a word in the log when a setup script has not made it yet. */
	template <class T>
	T* Load(const TSoftObjectPtr<T>& Soft)
	{
		return !Soft.IsNull() && FPackageName::DoesPackageExist(Soft.ToSoftObjectPath().GetLongPackageName()) ? Soft.LoadSynchronous() : nullptr;
	}

	static bool IsPlayer(const TWeakObjectPtr<AActor>& Actor, const APawn& Pawn)
	{
		return Actor.IsValid() && (Actor.Get() == &Pawn || Actor.Get() == Pawn.GetController() || Actor->GetOwner() == &Pawn);
	}
}

UGamepadSubsystem* UGamepadSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UGamepadSubsystem>() : nullptr;
}

void UGamepadSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	BuildContexts();
	// Before the first player exists: the input system copies the actions when it first uses them.
	AddLookModifiers();
	PlayerDevice::SetProvider(this);
	if (FSlateApplication::IsInitialized())
	{
		Processor = MakeShared<FGamepadInputProcessor>(*this);
		FSlateApplication::Get().RegisterInputPreProcessor(Processor);
	}
}

void UGamepadSubsystem::Deinitialize()
{
	if (Processor && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(Processor);
	}
	Processor.Reset();
	StopListening();
	FollowPawn(nullptr);
	RemoveLookModifiers();
	PlayerDevice::ClearProvider(this);
	Contexts.Reset();
	Super::Deinitialize();
}

// ---- Buttons ----

void UGamepadSubsystem::BuildContexts()
{
	const UGamepadSettings* Settings = GetDefault<UGamepadSettings>();
	// Contexts where the held key gives a second use. Elsewhere it is a button like the others.
	TSet<FSoftObjectPath> WithSecondUse;
	for (const FGamepadButtonMapping& Button : Settings->Buttons)
	{
		if (Button.bWithHeldKey)
		{
			WithSecondUse.Add(Button.Context.ToSoftObjectPath());
		}
	}
	for (const FGamepadButtonMapping& Button : Settings->Buttons)
	{
		if (!Button.Key.IsGamepadKey() || (Button.bWithHeldKey && !Settings->HeldKey.IsValid()))
		{
			continue;
		}
		UInputMappingContext* Base = GamepadPrivate::Load(Button.Context);
		UInputAction* Action = GamepadPrivate::Load(Button.Action);
		if (!Base || !Action)
		{
			continue;
		}
		FGamepadContext* Context = Contexts.FindByPredicate([Base](const FGamepadContext& Other) { return Other.Base == Base; });
		if (!Context)
		{
			Context = &Contexts.AddDefaulted_GetRef();
			Context->Base = Base;
			Context->Buttons = NewObject<UInputMappingContext>(this, FName(*(TEXT("Gamepad_") + Base->GetName())), RF_Transient);
			Context->bRebindable = Settings->RebindableContexts.Contains(Button.Context);
		}
		FEnhancedActionKeyMapping& Mapping = Context->Buttons->MapKey(Action, Button.Key);
		if (Settings->HeldKey.IsValid() && Button.Key != Settings->HeldKey && WithSecondUse.Contains(Button.Context.ToSoftObjectPath()))
		{
			// Without the held key too: the first use of a button must not come with the second.
			UHeldKeyTrigger* Trigger = NewObject<UHeldKeyTrigger>(Context->Buttons);
			Trigger->HeldKey = Settings->HeldKey;
			Trigger->bWithHeldKey = Button.bWithHeldKey;
			Mapping.Triggers.Add(Trigger);
		}
	}
}

TArray<UInputMappingContext*> UGamepadSubsystem::GetRebindableContexts() const
{
	TArray<UInputMappingContext*> Out;
	for (const FGamepadContext& Context : Contexts)
	{
		if (Context.bRebindable && Context.Buttons)
		{
			Out.Add(Context.Buttons);
		}
	}
	return Out;
}

void UGamepadSubsystem::FollowContexts(UEnhancedInputLocalPlayerSubsystem& Input) const
{
	for (const FGamepadContext& Context : Contexts)
	{
		int32 BasePriority = 0;
		int32 ButtonsPriority = 0;
		const bool bWanted = Input.HasMappingContext(Context.Base, BasePriority);
		const bool bThere = Input.HasMappingContext(Context.Buttons, ButtonsPriority);
		// One above: a button the game's context has too is ours, so that it knows the held key.
		if (bWanted && (!bThere || ButtonsPriority != BasePriority + 1))
		{
			Input.AddMappingContext(Context.Buttons, BasePriority + 1);
		}
		else if (!bWanted && bThere)
		{
			Input.RemoveMappingContext(Context.Buttons);
		}
	}
}

FKey UGamepadSubsystem::GetHeldKey(const UInputAction* Action, const FKey& Key) const
{
	for (const FGamepadContext& Context : Contexts)
	{
		if (!Context.Buttons)
		{
			continue;
		}
		for (const FEnhancedActionKeyMapping& Mapping : Context.Buttons->GetMappings())
		{
			if (Mapping.Action != Action || Mapping.Key != Key)
			{
				continue;
			}
			for (const TObjectPtr<UInputTrigger>& Trigger : Mapping.Triggers)
			{
				const UHeldKeyTrigger* Held = Cast<UHeldKeyTrigger>(Trigger.Get());
				if (Held && Held->bWithHeldKey)
				{
					return Held->HeldKey;
				}
			}
		}
	}
	return FKey();
}

// ---- Look ----

void UGamepadSubsystem::AddLookModifiers()
{
	for (const TSoftObjectPtr<UInputAction>& Soft : GetDefault<UGamepadSettings>()->LookActions)
	{
		UInputAction* Action = GamepadPrivate::Load(Soft);
		if (Action && !LookModifiers.Contains(Action))
		{
			UGamepadLookModifier* Modifier = NewObject<UGamepadLookModifier>(this, NAME_None, RF_Transient);
			// First: the curve wants the tilt itself, before a sensitivity.
			Action->Modifiers.Insert(Modifier, 0);
			LookModifiers.Add(Action, Modifier);
		}
	}
}

void UGamepadSubsystem::RemoveLookModifiers()
{
	for (const TPair<TObjectPtr<UInputAction>, TObjectPtr<UGamepadLookModifier>>& Entry : LookModifiers)
	{
		if (Entry.Key)
		{
			UInputModifier* Ours = Entry.Value;
			Entry.Key->Modifiers.RemoveAll([Ours](const TObjectPtr<UInputModifier>& Other) { return Other == Ours; });
		}
	}
	LookModifiers.Reset();
}

// ---- Device ----

APlayerController* UGamepadSubsystem::GetPlayer() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetFirstLocalPlayerController() : nullptr;
}

void UGamepadSubsystem::SetUsingGamepad(bool bGamepad)
{
	if (bUsingGamepad != bGamepad)
	{
		bUsingGamepad = bGamepad;
		PlayerDevice::OnChanged().Broadcast();
	}
}

bool UGamepadSubsystem::WantsPressOnce() const
{
	return bUsingGamepad && GetDefault<UGamepadPreferences>()->bPressOnce;
}

bool UGamepadSubsystem::WantsPointer() const
{
	const APlayerController* Player = bUsingGamepad && !PlayerDevice::DoesScreenReadGamepad() ? GetPlayer() : nullptr;
	return Player && Player->ShouldShowMouseCursor();
}

FText UGamepadSubsystem::GetKeyName(const FKey& Key) const
{
	if (const TCHAR* Name = GamepadPrivate::FindName(Key, GetDefault<UGamepadPreferences>()->ButtonStyle))
	{
		return FText::FromString(Name);
	}
	if (Key == EKeys::Gamepad_DPad_Up)
	{
		return GameText::Get(TEXT("Gamepad.Key.DPadUp"), LOCTEXT("DPadUp", "D-pad up"));
	}
	if (Key == EKeys::Gamepad_DPad_Down)
	{
		return GameText::Get(TEXT("Gamepad.Key.DPadDown"), LOCTEXT("DPadDown", "D-pad down"));
	}
	if (Key == EKeys::Gamepad_DPad_Left)
	{
		return GameText::Get(TEXT("Gamepad.Key.DPadLeft"), LOCTEXT("DPadLeft", "D-pad left"));
	}
	if (Key == EKeys::Gamepad_DPad_Right)
	{
		return GameText::Get(TEXT("Gamepad.Key.DPadRight"), LOCTEXT("DPadRight", "D-pad right"));
	}
	if (Key == EKeys::Gamepad_Left2D)
	{
		return GameText::Get(TEXT("Gamepad.Key.LeftStick"), LOCTEXT("LeftStick", "left stick"));
	}
	if (Key == EKeys::Gamepad_Right2D)
	{
		return GameText::Get(TEXT("Gamepad.Key.RightStick"), LOCTEXT("RightStick", "right stick"));
	}
	return FText::GetEmpty();
}

UTexture2D* UGamepadSubsystem::GetKeyIcon(const FKey& Key) const
{
	const FGamepadKeyIcon* Icon = GetDefault<UGamepadSettings>()->Icons.FindByPredicate([&Key](const FGamepadKeyIcon& Other) { return Other.Key == Key; });
	if (!Icon)
	{
		return nullptr;
	}
	const TSoftObjectPtr<UTexture2D>& Soft = GetDefault<UGamepadPreferences>()->ButtonStyle == EGamepadButtonStyle::PlayStation ? Icon->PlayStation : Icon->Xbox;
	const FSoftObjectPath Path = Soft.ToSoftObjectPath();
	if (const TObjectPtr<UTexture2D>* Loaded = LoadedIcons.Find(Path))
	{
		return *Loaded;
	}
	UTexture2D* Texture = GamepadPrivate::Load(Soft);
	LoadedIcons.Add(Path, Texture);
	return Texture;
}

// ---- Vibrations ----

void UGamepadSubsystem::Vibrate(float Strength, float Seconds, bool bHeavy)
{
	const float Wanted = FMath::Clamp(Strength * GetDefault<UGamepadPreferences>()->Vibration, 0.f, 1.f);
	APlayerController* Player = GetPlayer();
	if (bUsingGamepad && Player && Wanted > 0.f && Seconds > 0.f)
	{
		Player->PlayDynamicForceFeedback(Wanted, Seconds, bHeavy, !bHeavy, bHeavy, !bHeavy, EDynamicForceFeedbackAction::Start, 0);
	}
}

void UGamepadSubsystem::HandleEvent(const FEventContext& Context, const FGamepadVibration& Vibration)
{
	const APlayerController* Player = GetPlayer();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (Pawn && (GamepadPrivate::IsPlayer(Context.Instigator, *Pawn) || GamepadPrivate::IsPlayer(Context.Sender, *Pawn)))
	{
		Vibrate(Vibration.Strength, Vibration.Seconds, Vibration.bHeavy);
	}
}

void UGamepadSubsystem::HandleDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage > 0.f)
	{
		const FGamepadVibration& Hurt = GetDefault<UGamepadSettings>()->HurtVibration;
		Vibrate(Hurt.Strength, Hurt.Seconds, Hurt.bHeavy);
	}
}

void UGamepadSubsystem::ListenToWorld(UWorld* World)
{
	StopListening();
	ListenedWorld = World;
	UGameplayEventBus* Bus = UGameplayEventBus::Get(World);
	if (!Bus)
	{
		return;
	}
	for (const FGamepadVibration& Vibration : GetDefault<UGamepadSettings>()->Vibrations)
	{
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Vibration.Event, /*ErrorIfNotFound*/ false);
		if (Tag.IsValid()) // else the plugin that publishes it is absent
		{
			EventHandles.Emplace(Tag, Bus->SubscribeNative(Tag, this, [this, Vibration](const FEventContext& Context) { HandleEvent(Context, Vibration); }));
		}
	}
}

void UGamepadSubsystem::StopListening()
{
	if (UGameplayEventBus* Bus = ListenedWorld.IsValid() ? UGameplayEventBus::Get(ListenedWorld.Get()) : nullptr)
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Entry : EventHandles)
		{
			Bus->Unsubscribe(Entry.Key, Entry.Value);
		}
	}
	EventHandles.Reset();
	ListenedWorld.Reset();
}

void UGamepadSubsystem::FollowPawn(APawn* Pawn)
{
	if (LastPawn.Get() == Pawn)
	{
		return;
	}
	if (APawn* Old = LastPawn.Get())
	{
		Old->OnTakeAnyDamage.RemoveDynamic(this, &UGamepadSubsystem::HandleDamage);
	}
	LastPawn = Pawn;
	if (Pawn)
	{
		Pawn->OnTakeAnyDamage.AddUniqueDynamic(this, &UGamepadSubsystem::HandleDamage);
	}
}

// ---- Each frame ----

UWorld* UGamepadSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetWorld() : nullptr;
}

ETickableTickType UGamepadSubsystem::GetTickableTickType() const
{
	return HasAnyFlags(RF_ClassDefaultObject) ? ETickableTickType::Never : ETickableTickType::Always;
}

TStatId UGamepadSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGamepadSubsystem, STATGROUP_Tickables);
}

void UGamepadSubsystem::Tick(float DeltaTime)
{
	UWorld* World = GetTickableGameObjectWorld();
	if (World && World != ListenedWorld.Get())
	{
		ListenToWorld(World);
	}
	const APlayerController* Player = GetPlayer();
	FollowPawn(Player ? Player->GetPawn() : nullptr);
	const ULocalPlayer* LocalPlayer = Player ? Player->GetLocalPlayer() : nullptr;
	if (UEnhancedInputLocalPlayerSubsystem* Input = LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr)
	{
		FollowContexts(*Input);
	}
}

// ---- Choices ----

void UGamepadSubsystem::SetButtonStyle(EGamepadButtonStyle Style)
{
	UGamepadPreferences* Preferences = GetMutableDefault<UGamepadPreferences>();
	Preferences->ButtonStyle = Style;
	Preferences->SaveConfig();
	PlayerDevice::OnChanged().Broadcast();
}

void UGamepadSubsystem::SetVibration(float Strength)
{
	UGamepadPreferences* Preferences = GetMutableDefault<UGamepadPreferences>();
	Preferences->Vibration = FMath::Clamp(Strength, 0.f, 1.f);
	Preferences->SaveConfig();
}

void UGamepadSubsystem::SetPressOnce(bool bPressOnce)
{
	UGamepadPreferences* Preferences = GetMutableDefault<UGamepadPreferences>();
	Preferences->bPressOnce = bPressOnce;
	Preferences->SaveConfig();
	PlayerDevice::OnChanged().Broadcast();
}

TArray<FString> UGamepadSubsystem::Describe() const
{
	const UGamepadPreferences* Preferences = GetDefault<UGamepadPreferences>();
	TArray<FString> Lines;
	Lines.Add(FString::Printf(TEXT("in hand: %s, buttons: %s, vibration %.0f%%, press once: %s, pointer: %s"),
		bUsingGamepad ? TEXT("gamepad") : TEXT("keyboard and mouse"), *UEnum::GetValueAsString(Preferences->ButtonStyle), Preferences->Vibration * 100.f,
		Preferences->bPressOnce ? TEXT("yes") : TEXT("no"), WantsPointer() ? TEXT("on") : TEXT("off")));
	for (const FGamepadContext& Context : Contexts)
	{
		Lines.Add(FString::Printf(TEXT("%s:"), *GetNameSafe(Context.Base)));
		for (const FEnhancedActionKeyMapping& Mapping : Context.Buttons->GetMappings())
		{
			Lines.Add(FString::Printf(TEXT("  %s: %s"), *GetNameSafe(Mapping.Action),
				*PlayerDevice::GetKeyName(Mapping.Key, GetHeldKey(Mapping.Action, Mapping.Key)).ToString()));
		}
	}
	for (const FGamepadButtonMapping& Button : GetDefault<UGamepadSettings>()->Buttons)
	{
		if (!GamepadPrivate::Load(Button.Action))
		{
			Lines.Add(FString::Printf(TEXT("absent: %s (its setup script has not run)"), *Button.Action.GetAssetName()));
		}
	}
	return Lines;
}

#undef LOCTEXT_NAMESPACE
