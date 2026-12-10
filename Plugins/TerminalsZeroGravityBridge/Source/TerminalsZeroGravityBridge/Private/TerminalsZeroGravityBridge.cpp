#include "TerminalsZeroGravityBridge.h"

#include "TerminalSubsystem.h"
#include "Text/GameTextSettings.h"
#include "ZeroGravitySubsystem.h"
#include "ZeroGravityVolume.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "TerminalsZeroGravity"

namespace TerminalsZeroGravityTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Gravity, "Terminal.Command.Gravity", "Terminal commands on the gravity of an area (Target).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Gravity_Off, "Terminal.Command.Gravity.Off", "Switches the gravity of Target off.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Gravity_Unstable, "Terminal.Command.Gravity.Unstable", "Makes the gravity of Target unstable.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Gravity_Normal, "Terminal.Command.Gravity.Normal", "Gives Target its gravity back.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Gravity_Toggle, "Terminal.Command.Gravity.Toggle", "Switches the gravity of Target off or back on.");
}

namespace TerminalsZeroGravityPrivate
{
	static FText Txt(const TCHAR* Key, const FText& Default)
	{
		return GameText::Get(FName(Key), Default);
	}

	static const TCHAR* ValuePrefix = TEXT("Gravity.");
}

using namespace TerminalsZeroGravityPrivate;

const FName UTerminalGravityHandler::RequestSource(TEXT("Terminals"));

FName UTerminalGravityHandler::ValueKey(const FGameplayTag& Area)
{
	return FName(*(FString(ValuePrefix) + (Area.IsValid() ? Area.ToString() : FString(TEXT("All")))));
}

UTerminalGravityHandler::UTerminalGravityHandler()
{
	Commands.AddTag(TerminalsZeroGravityTags::Terminal_Command_Gravity);
}

FTerminalCommandResult UTerminalGravityHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	UZeroGravitySubsystem* Gravity = UZeroGravitySubsystem::Get(Context.Terminal);
	if (!Gravity)
	{
		return FTerminalCommandResult::Fail();
	}
	const FGameplayTag& Area = Context.Command.Target;
	const FGameplayTag& Tag = Context.Command.Command;

	EZeroGravityState State = EZeroGravityState::Off;
	if (Tag.MatchesTagExact(TerminalsZeroGravityTags::Terminal_Command_Gravity_Unstable))
	{
		State = EZeroGravityState::Unstable;
	}
	else if (Tag.MatchesTagExact(TerminalsZeroGravityTags::Terminal_Command_Gravity_Normal))
	{
		State = EZeroGravityState::Normal;
	}
	else if (Tag.MatchesTagExact(TerminalsZeroGravityTags::Terminal_Command_Gravity_Toggle))
	{
		UTerminalSubsystem* Terminals = UTerminalSubsystem::Get(Context.Terminal);
		int32 Current = 0;
		const bool bOurs = Terminals && Terminals->GetValue(ValueKey(Area), Current) && Current != (int32)EZeroGravityState::Normal;
		State = bOurs ? EZeroGravityState::Normal : EZeroGravityState::Off;
	}

	UTerminalSubsystem* Terminals = UTerminalSubsystem::Get(Context.Terminal);
	if (State == EZeroGravityState::Normal)
	{
		Gravity->ClearAreaState(Area, RequestSource);
		if (Terminals)
		{
			Terminals->ClearValue(ValueKey(Area));
		}
	}
	else
	{
		Gravity->SetAreaState(Area, State, RequestSource);
		if (Terminals)
		{
			Terminals->SetValue(ValueKey(Area), (int32)State);
		}
	}

	const TArray<AZeroGravityVolume*> Volumes = Gravity->GetVolumes(Area);
	if (Volumes.Num() == 0)
	{
		return FTerminalCommandResult::Fail(Txt(TEXT("TerminalsZeroGravity.NoVolume"), LOCTEXT("NoVolume", "NO GRAVITY PLATING IN THIS AREA.")));
	}
	FTerminalCommandResult Result;
	switch (State)
	{
	case EZeroGravityState::Off: Result = FTerminalCommandResult::Ok(Txt(TEXT("TerminalsZeroGravity.Off"), LOCTEXT("Off", "GRAVITY PLATING DISENGAGED."))); break;
	case EZeroGravityState::Unstable: Result = FTerminalCommandResult::Ok(Txt(TEXT("TerminalsZeroGravity.Unstable"), LOCTEXT("Unstable", "GRAVITY PLATING IN TEST CYCLE."))); break;
	default: Result = FTerminalCommandResult::Ok(Txt(TEXT("TerminalsZeroGravity.Normal"), LOCTEXT("Normal", "GRAVITY PLATING ENGAGED."))); break;
	}
	// Another source (a failing generator) still decides.
	if (State == EZeroGravityState::Normal && Volumes[0]->GetState() != EZeroGravityState::Normal)
	{
		Result.Lines.Add(Txt(TEXT("TerminalsZeroGravity.Overridden"), LOCTEXT("Overridden", "WARNING: GENERATOR FAULT, GRAVITY STILL FAILING.")));
	}
	return Result;
}

FTerminalCommandStatus UTerminalGravityHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	const UZeroGravitySubsystem* Gravity = UZeroGravitySubsystem::Get(Context.Terminal);
	const TArray<AZeroGravityVolume*> Volumes = Gravity ? Gravity->GetVolumes(Context.Command.Target) : TArray<AZeroGravityVolume*>();
	if (Volumes.Num() == 0 || !Volumes[0])
	{
		return FTerminalCommandStatus::Make(Txt(TEXT("Terminals.Status.Offline"), LOCTEXT("Offline", "OFFLINE")), true);
	}
	switch (Volumes[0]->GetState())
	{
	case EZeroGravityState::Off: return FTerminalCommandStatus::Make(Txt(TEXT("TerminalsZeroGravity.Status.Off"), LOCTEXT("StatusOff", "OFF")), true);
	case EZeroGravityState::Unstable: return FTerminalCommandStatus::Make(Txt(TEXT("TerminalsZeroGravity.Status.Unstable"), LOCTEXT("StatusUnstable", "UNSTABLE")), true);
	default: return FTerminalCommandStatus::Make(Txt(TEXT("TerminalsZeroGravity.Status.On"), LOCTEXT("StatusOn", "ON")));
	}
}

// ---- Bridge ------------------------------------------------------------------------------------

bool UTerminalsZeroGravityBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTerminalsZeroGravityBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameInstance* GameInstance = InWorld.GetGameInstance();
	UTerminalSubsystem* Terminals = GameInstance ? GameInstance->GetSubsystem<UTerminalSubsystem>() : nullptr;
	if (!Terminals)
	{
		return;
	}
	Handler = NewObject<UTerminalGravityHandler>(Terminals);
	Terminals->RegisterHandler(Handler);
	Terminals->OnRestored.AddDynamic(this, &UTerminalsZeroGravityBridge::ReapplySaved);
	BoundTerminals = Terminals;
	ReapplySaved();
}

void UTerminalsZeroGravityBridge::Deinitialize()
{
	if (UTerminalSubsystem* Terminals = BoundTerminals.Get())
	{
		Terminals->UnregisterHandler(Handler);
		Terminals->OnRestored.RemoveDynamic(this, &UTerminalsZeroGravityBridge::ReapplySaved);
	}
	Handler = nullptr;
	BoundTerminals.Reset();
	Super::Deinitialize();
}

void UTerminalsZeroGravityBridge::ReapplySaved()
{
	UTerminalSubsystem* Terminals = BoundTerminals.Get();
	UZeroGravitySubsystem* Gravity = GetWorld() ? GetWorld()->GetSubsystem<UZeroGravitySubsystem>() : nullptr;
	if (!Terminals || !Gravity)
	{
		return;
	}
	Gravity->ClearSource(UTerminalGravityHandler::RequestSource);
	for (const TPair<FName, int32>& Pair : Terminals->GetValues())
	{
		FString Key = Pair.Key.ToString();
		if (!Key.RemoveFromStart(ValuePrefix))
		{
			continue;
		}
		const FGameplayTag Area = Key == TEXT("All") ? FGameplayTag() : FGameplayTag::RequestGameplayTag(FName(*Key), false);
		if (Key != TEXT("All") && !Area.IsValid())
		{
			continue;
		}
		const EZeroGravityState State = (EZeroGravityState)FMath::Clamp(Pair.Value, 0, 2);
		if (State != EZeroGravityState::Normal)
		{
			Gravity->SetAreaState(Area, State, UTerminalGravityHandler::RequestSource);
		}
	}
}

#undef LOCTEXT_NAMESPACE
