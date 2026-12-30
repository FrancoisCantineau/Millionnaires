#include "PauseMenuKeys.h"

#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedActionKeyMapping.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "Input/HeldKeyTrigger.h"
#include "Input/PlayerDevice.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "PauseMenuSettings.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PauseMenuKeys"

void UPauseMenuKeys::Start()
{
	Contexts.Reset();
	Rows.RemoveAll([](const FPauseMenuKeyRow& Row) { return !Row.Apply; });
	for (const TSoftObjectPtr<UInputMappingContext>& Soft : GetDefault<UPauseMenuSettings>()->RebindableContexts)
	{
		ReadContext(Soft.IsNull() ? nullptr : Soft.LoadSynchronous());
	}
	WriteChoices();
}

void UPauseMenuKeys::AddContext(UInputMappingContext* Context)
{
	if (ReadContext(Context))
	{
		WriteChoices();
	}
}

bool UPauseMenuKeys::ReadContext(UInputMappingContext* Context)
{
	if (!Context || Contexts.Contains(Context))
	{
		return false;
	}
	const int32 ContextIndex = Contexts.Add(Context);
	const TArray<FEnhancedActionKeyMapping>& Mappings = Context->GetMappings();
	for (int32 Index = 0; Index < Mappings.Num(); ++Index)
	{
		const FEnhancedActionKeyMapping& Mapping = Mappings[Index];
		if (!Mapping.Action)
		{
			continue;
		}
		const FString ActionName = Mapping.Action->GetName();
		const FString Part = GetPart(Mapping);
		const FString Prefix = ActionName + Part + TEXT("|");
		// Already in another context, where the player may have changed it since.
		FPauseMenuKeyRow* Row = Rows.FindByPredicate([&Prefix, &Mapping](const FPauseMenuKeyRow& Other)
		{
			return !Other.Apply && Other.Id == Prefix + Mapping.Key.ToString();
		});
		if (!Row)
		{
			if (!IsAllowed(Mapping.Key, Mapping.Key.IsGamepadKey()))
			{
				continue;
			}
			Row = &Rows.AddDefaulted_GetRef();
			Row->Id = Prefix + Mapping.Key.ToString();
			Row->Label = MakeLabel(ActionName, Part);
			Row->Default = Mapping.Key;
			Row->Current = Mapping.Key;
		}
		for (const TObjectPtr<UInputTrigger>& Trigger : Mapping.Triggers)
		{
			const UHeldKeyTrigger* Held = Cast<UHeldKeyTrigger>(Trigger.Get());
			if (Held && Held->bWithHeldKey)
			{
				Row->HeldKey = Held->HeldKey;
			}
		}
		Row->Mappings.Emplace(ContextIndex, Index);
	}
	return true;
}

void UPauseMenuKeys::WriteChoices()
{
	for (FPauseMenuKeyRow& Row : Rows)
	{
		if (!Row.Apply)
		{
			Write(Row, GetChosenKey(Row));
		}
	}
	RefreshInput();
}

void UPauseMenuKeys::Stop()
{
	for (FPauseMenuKeyRow& Row : Rows)
	{
		Write(Row, Row.Default);
	}
	Rows.Reset();
	Contexts.Reset();
}

void UPauseMenuKeys::AddExternalKey(FName Id, const FText& Label, const FKey& Default, TFunction<void(const FKey&)> Apply)
{
	if (!Apply || Find(Id.ToString()))
	{
		return;
	}
	FPauseMenuKeyRow& Row = Rows.AddDefaulted_GetRef();
	Row.Id = Id.ToString();
	Row.Label = Label;
	Row.Default = Default;
	Row.Current = Default;
	Row.Apply = MoveTemp(Apply);
	const FKey Chosen = GetChosenKey(Row);
	if (Chosen != Default)
	{
		Write(Row, Chosen);
	}
}

void UPauseMenuKeys::RemoveExternalKey(FName Id)
{
	const FString RowId = Id.ToString();
	const int32 Index = Rows.IndexOfByPredicate([&RowId](const FPauseMenuKeyRow& Row) { return Row.Id == RowId; });
	if (Rows.IsValidIndex(Index))
	{
		Write(Rows[Index], Rows[Index].Default);
		Rows.RemoveAt(Index);
	}
}

const FPauseMenuKeyRow* UPauseMenuKeys::Find(const FString& Id) const
{
	return Rows.FindByPredicate([&Id](const FPauseMenuKeyRow& Row) { return Row.Id == Id; });
}

bool UPauseMenuKeys::IsAllowed(const FKey& Key, bool bGamepad)
{
	if (!Key.IsValid() || Key.IsAnalog() || Key.IsTouch() || Key.IsGamepadKey() != bGamepad)
	{
		return false;
	}
	const UPauseMenuSettings* Settings = GetDefault<UPauseMenuSettings>();
	return !Settings->PauseKeys.Contains(Key);
}

FText UPauseMenuKeys::SetKey(const FString& Id, const FKey& Key)
{
	FPauseMenuKeyRow* Row = Rows.FindByPredicate([&Id](const FPauseMenuKeyRow& Other) { return Other.Id == Id; });
	if (!Row || !IsAllowed(Key, Row->Default.IsGamepadKey()) || Row->Current == Key)
	{
		return FText::GetEmpty();
	}
	if (Rows.ContainsByPredicate([&Key](const FPauseMenuKeyRow& Other) { return Other.HeldKey == Key && Key.IsValid(); }))
	{
		return FText::Format(GameText::Get(TEXT("PauseMenu.Key.Reserved"), LOCTEXT("Reserved", "{0} is held to give the other buttons their second use.")),
			PlayerDevice::GetKeyName(Key));
	}
	const FKey Old = Row->Current;
	FText Told;
	for (FPauseMenuKeyRow& Other : Rows)
	{
		if (&Other != Row && Other.Current == Key && Other.HeldKey == Row->HeldKey)
		{
			Write(Other, Old);
			Told = FText::Format(GameText::Get(TEXT("PauseMenu.Key.Swapped"), LOCTEXT("Swapped", "{0} was on this key. It is now on {1}.")),
				Other.Label, PlayerDevice::GetKeyName(Old, Other.HeldKey));
		}
	}
	Write(*Row, Key);
	RememberChanges();
	RefreshInput();
	return Told;
}

void UPauseMenuKeys::ResetAll()
{
	for (FPauseMenuKeyRow& Row : Rows)
	{
		Write(Row, Row.Default);
	}
	RememberChanges();
	RefreshInput();
}

FString UPauseMenuKeys::GetPart(const FEnhancedActionKeyMapping& Mapping)
{
	if (Mapping.Action->ValueType != EInputActionValueType::Axis2D)
	{
		return FString();
	}
	// The usual way to make a direction of a key: swizzle = the other axis, negate = the other way.
	bool bOtherAxis = false;
	bool bNegative = false;
	for (const TObjectPtr<UInputModifier>& Modifier : Mapping.Modifiers)
	{
		bOtherAxis |= Cast<UInputModifierSwizzleAxis>(Modifier.Get()) != nullptr;
		bNegative |= Cast<UInputModifierNegate>(Modifier.Get()) != nullptr;
	}
	if (bOtherAxis)
	{
		return bNegative ? TEXT(".Back") : TEXT(".Forward");
	}
	return bNegative ? TEXT(".Left") : TEXT(".Right");
}

FText UPauseMenuKeys::MakeLabel(const FString& ActionName, const FString& Part)
{
	const FString Name = ActionName + Part;
	FString Plain = Name;
	Plain.RemoveFromStart(TEXT("IA_"));
	Plain.ReplaceCharInline(TEXT('_'), TEXT(' '));
	Plain.ReplaceCharInline(TEXT('.'), TEXT(' '));
	return GameText::Get(FName(*(TEXT("PauseMenu.Key.") + Name)), FText::FromString(Plain));
}

void UPauseMenuKeys::Write(FPauseMenuKeyRow& Row, const FKey& Key)
{
	Row.Current = Key;
	for (const TPair<int32, int32>& Where : Row.Mappings)
	{
		UInputMappingContext* Context = Contexts.IsValidIndex(Where.Key) ? Contexts[Where.Key].Get() : nullptr;
		if (Context && Context->GetMappings().IsValidIndex(Where.Value))
		{
			Context->GetMapping(Where.Value).Key = Key;
		}
	}
	if (Row.Apply)
	{
		Row.Apply(Key);
	}
}

FKey UPauseMenuKeys::GetChosenKey(const FPauseMenuKeyRow& Row) const
{
	const FPauseMenuKeyChange* Change = GetDefault<UPauseMenuPreferences>()->Keys.FindByPredicate(
		[&Row](const FPauseMenuKeyChange& Other) { return Other.Row == Row.Id; });
	return Change && IsAllowed(Change->Key, Row.Default.IsGamepadKey()) ? Change->Key : Row.Default;
}

void UPauseMenuKeys::RememberChanges() const
{
	TArray<FPauseMenuKeyChange>& Changes = GetMutableDefault<UPauseMenuPreferences>()->Keys;
	// Those of a disabled plugin stay for the day it comes back.
	Changes.RemoveAll([this](const FPauseMenuKeyChange& Change) { return Find(Change.Row) != nullptr; });
	for (const FPauseMenuKeyRow& Row : Rows)
	{
		if (Row.Current != Row.Default)
		{
			FPauseMenuKeyChange& Change = Changes.AddDefaulted_GetRef();
			Change.Row = Row.Id;
			Change.Key = Row.Current;
		}
	}
}

void UPauseMenuKeys::RefreshInput() const
{
	const UGameInstance* GameInstance = GetTypedOuter<UGameInstance>();
	const APlayerController* Player = GameInstance ? GameInstance->GetFirstLocalPlayerController() : nullptr;
	const ULocalPlayer* LocalPlayer = Player ? Player->GetLocalPlayer() : nullptr;
	if (UEnhancedInputLocalPlayerSubsystem* Input = LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr)
	{
		Input->RequestRebuildControlMappings();
	}
}

#undef LOCTEXT_NAMESPACE
