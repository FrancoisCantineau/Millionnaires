#include "ShortcutSubsystem.h"

#include "Core/GameplayEventContext.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "ShortcutComponent.h"
#include "ShortcutNetworkDefinition.h"
#include "ShortcutSettings.h"
#include "ShortcutTags.h"
#include "ShortcutsLog.h"
#include "StructUtils/InstancedStruct.h"
#include "Text/GameTextSettings.h"

UShortcutSubsystem* UShortcutSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UShortcutSubsystem>() : nullptr;
}

void UShortcutSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// The registry must exist before we register (subsystem init order is not guaranteed).
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	if (Bus)
	{
		UnlockRequestHandle = Bus->SubscribeNative(ShortcutTags::Event_Shortcut_UnlockRequested, this,
			[this](const FEventContext& Context) { HandleUnlockRequested(Context); });
	}

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("Shortcuts"), this);
	}
}

void UShortcutSubsystem::Deinitialize()
{
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		Bus->Unsubscribe(ShortcutTags::Event_Shortcut_UnlockRequested, UnlockRequestHandle);
	}
	Placed.Reset();
	Super::Deinitialize();
}

void UShortcutSubsystem::HandleUnlockRequested(const FEventContext& Context)
{
	for (const FGameplayTag& Tag : Context.AdditionalTags)
	{
		UnlockShortcut(Tag);
	}
}

void UShortcutSubsystem::Publish(const FGameplayTag& EventTag, const FGameplayTag& ShortcutTag, AActor* PlacedActor, AActor* Who, float Magnitude) const
{
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		Bus->PublishEventWithDetails(EventTag, PlacedActor, FGameplayTagContainer(ShortcutTag), Magnitude, NAME_None, Who);
	}
}

// --- State --------------------------------------------------------------------------------------

bool UShortcutSubsystem::UnlockShortcut(FGameplayTag ShortcutTag, AActor* PlacedActor, AActor* Opener)
{
	if (!ShortcutTag.IsValid() || Unlocked.HasTagExact(ShortcutTag))
	{
		return false;
	}
	Unlocked.AddTag(ShortcutTag);
	Spotted.RemoveTag(ShortcutTag);
	StepsDone.Remove(ShortcutTag);
	UE_LOG(LogShortcuts, Log, TEXT("%s opened"), *ShortcutTag.ToString());

	OnShortcutUnlocked.Broadcast(ShortcutTag);
	OnShortcutsChanged.Broadcast();
	Publish(ShortcutTags::Event_Shortcut_Unlocked, ShortcutTag, PlacedActor, Opener);
	return true;
}

bool UShortcutSubsystem::SpotShortcut(FGameplayTag ShortcutTag, AActor* PlacedActor)
{
	if (!ShortcutTag.IsValid() || Unlocked.HasTagExact(ShortcutTag) || Spotted.HasTagExact(ShortcutTag))
	{
		return false;
	}
	Spotted.AddTag(ShortcutTag);
	OnShortcutsChanged.Broadcast();
	Publish(ShortcutTags::Event_Shortcut_Spotted, ShortcutTag, PlacedActor, nullptr);
	return true;
}

void UShortcutSubsystem::SetShortcutBlocked(FGameplayTag ShortcutTag, FName Source, bool bBlocked)
{
	if (!ShortcutTag.IsValid())
	{
		return;
	}
	const bool bWasBlocked = Blockers.Contains(ShortcutTag);
	if (bBlocked)
	{
		Blockers.FindOrAdd(ShortcutTag).Add(Source);
	}
	else if (TSet<FName>* Sources = Blockers.Find(ShortcutTag))
	{
		Sources->Remove(Source);
		if (Sources->Num() == 0)
		{
			Blockers.Remove(ShortcutTag);
		}
	}
	if (bWasBlocked != Blockers.Contains(ShortcutTag))
	{
		OnShortcutsChanged.Broadcast();
	}
}

bool UShortcutSubsystem::IsShortcutUsable(FGameplayTag ShortcutTag) const
{
	return Unlocked.HasTagExact(ShortcutTag) && !Blockers.Contains(ShortcutTag);
}

EShortcutState UShortcutSubsystem::GetShortcutState(FGameplayTag ShortcutTag) const
{
	if (Unlocked.HasTagExact(ShortcutTag))
	{
		return Blockers.Contains(ShortcutTag) ? EShortcutState::Blocked : EShortcutState::Open;
	}
	return Spotted.HasTagExact(ShortcutTag) ? EShortcutState::Spotted : EShortcutState::Unknown;
}

TArray<FGameplayTag> UShortcutSubsystem::GetKnownShortcuts() const
{
	TArray<FGameplayTag> Known;
	if (const UShortcutNetworkDefinition* Definition = GetNetwork())
	{
		for (const FShortcutDef& Def : Definition->Shortcuts)
		{
			if (Unlocked.HasTagExact(Def.Tag) || Spotted.HasTagExact(Def.Tag))
			{
				Known.AddUnique(Def.Tag);
			}
		}
	}
	for (const FGameplayTagContainer* Tags : { &Unlocked, &Spotted })
	{
		for (const FGameplayTag& Tag : *Tags)
		{
			Known.AddUnique(Tag);
		}
	}
	return Known;
}

FGameplayTagContainer UShortcutSubsystem::GetUsable() const
{
	FGameplayTagContainer Usable;
	for (const FGameplayTag& Tag : Unlocked)
	{
		if (!Blockers.Contains(Tag))
		{
			Usable.AddTag(Tag);
		}
	}
	return Usable;
}

int32 UShortcutSubsystem::GetSteps(FGameplayTag ShortcutTag) const
{
	return StepsDone.FindRef(ShortcutTag);
}

void UShortcutSubsystem::SetSteps(FGameplayTag ShortcutTag, int32 Steps)
{
	if (ShortcutTag.IsValid() && !Unlocked.HasTagExact(ShortcutTag))
	{
		StepsDone.Add(ShortcutTag, Steps);
	}
}

void UShortcutSubsystem::ResetAllShortcuts()
{
	Unlocked.Reset();
	Spotted.Reset();
	StepsDone.Reset();
	OnShortcutsRestored.Broadcast();
	OnShortcutsChanged.Broadcast();
}

FInstancedStruct UShortcutSubsystem::CaptureState_Implementation() const
{
	FShortcutSaveData Data;
	Data.UnlockedShortcuts = Unlocked;
	Data.SpottedShortcuts = Spotted;
	Data.Steps = StepsDone;
	return FInstancedStruct::Make(Data);
}

void UShortcutSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FShortcutSaveData* Data = InState.GetPtr<FShortcutSaveData>())
	{
		Unlocked = Data->UnlockedShortcuts;
		Spotted = Data->SpottedShortcuts;
		StepsDone = Data->Steps;
		OnShortcutsRestored.Broadcast();
		OnShortcutsChanged.Broadcast();
	}
}

// --- Network ------------------------------------------------------------------------------------

UShortcutNetworkDefinition* UShortcutSubsystem::GetNetwork() const
{
	if (!Network)
	{
		const TSoftObjectPtr<UShortcutNetworkDefinition>& Asset = GetDefault<UShortcutSettings>()->Network;
		Network = Asset.IsNull() ? nullptr : Asset.LoadSynchronous();
	}
	return Network;
}

FText UShortcutSubsystem::GetShortcutName(FGameplayTag ShortcutTag) const
{
	const UShortcutNetworkDefinition* Definition = GetNetwork();
	const FShortcutDef* Def = Definition ? Definition->FindShortcut(ShortcutTag) : nullptr;
	return Def && !Def->Name.IsEmpty() ? Def->Name
		: GameText::Get(FName(*(TEXT("Shortcut.Name.") + ShortcutTag.ToString())), FText::FromName(ShortcutTag.GetTagLeafName()));
}

FShortcutTravel UShortcutSubsystem::GetTravel(FGameplayTag From, FGameplayTag To, bool bForCrew) const
{
	FShortcutTravel Travel;
	const UShortcutNetworkDefinition* Definition = GetNetwork();
	if (!Definition)
	{
		return Travel;
	}
	const FGameplayTag A = Definition->FindNode(From);
	const FGameplayTag B = Definition->FindNode(To);
	TArray<FGameplayTag> None;
	Travel.bFound = Definition->FindWay(A, B, FGameplayTagContainer(), bForCrew, Travel.UsualMinutes, None)
		&& Definition->FindWay(A, B, GetUsable(), bForCrew, Travel.Minutes, Travel.Shortcuts);
	return Travel;
}

float UShortcutSubsystem::GetRoundTripRatio(FGameplayTag Zone, bool bForCrew) const
{
	const UShortcutNetworkDefinition* Definition = GetNetwork();
	if (!Definition)
	{
		return 1.f;
	}
	const FShortcutTravel Out = GetTravel(Definition->HomeZone, Zone, bForCrew);
	const FShortcutTravel Back = GetTravel(Zone, Definition->HomeZone, bForCrew);
	const float Usual = Out.UsualMinutes + Back.UsualMinutes;
	return Out.bFound && Back.bFound && Usual > 0.f ? FMath::Clamp((Out.Minutes + Back.Minutes) / Usual, 0.f, 1.f) : 1.f;
}

bool UShortcutSubsystem::FindUsefulShut(FGameplayTag From, FGameplayTag To, FGameplayTag& OutShortcut, float& OutMinutesSaved) const
{
	OutShortcut = FGameplayTag();
	OutMinutesSaved = 0.f;
	const UShortcutNetworkDefinition* Definition = GetNetwork();
	const FShortcutTravel Now = GetTravel(From, To);
	if (!Definition || !Now.bFound)
	{
		return false;
	}
	const FGameplayTag A = Definition->FindNode(From);
	const FGameplayTag B = Definition->FindNode(To);
	for (const FShortcutDef& Def : Definition->Shortcuts)
	{
		if (!Spotted.HasTagExact(Def.Tag))
		{
			continue;
		}
		FGameplayTagContainer Open = GetUsable();
		Open.AddTag(Def.Tag);
		float Minutes = 0.f;
		TArray<FGameplayTag> Way;
		if (Definition->FindWay(A, B, Open, false, Minutes, Way) && Now.Minutes - Minutes > OutMinutesSaved + KINDA_SMALL_NUMBER)
		{
			OutShortcut = Def.Tag;
			OutMinutesSaved = Now.Minutes - Minutes;
		}
	}
	return OutShortcut.IsValid();
}

// --- Placed shortcuts ---------------------------------------------------------------------------

void UShortcutSubsystem::RegisterPlaced(UShortcutComponent* Component)
{
	Placed.RemoveAll([](const TWeakObjectPtr<UShortcutComponent>& Entry) { return !Entry.IsValid(); });
	Placed.AddUnique(Component);
	OnShortcutsChanged.Broadcast();
}

void UShortcutSubsystem::UnregisterPlaced(UShortcutComponent* Component)
{
	Placed.RemoveAll([Component](const TWeakObjectPtr<UShortcutComponent>& Entry) { return !Entry.IsValid() || Entry.Get() == Component; });
}

TArray<UShortcutComponent*> UShortcutSubsystem::GetPlacedShortcuts() const
{
	TArray<UShortcutComponent*> Result;
	for (const TWeakObjectPtr<UShortcutComponent>& Entry : Placed)
	{
		if (UShortcutComponent* Component = Entry.Get())
		{
			Result.Add(Component);
		}
	}
	return Result;
}

// --- Console ------------------------------------------------------------------------------------

#if !UE_BUILD_SHIPPING

namespace ShortcutsConsole
{
	static void Print(const FString& Message)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 8.f, FColor::Cyan, Message);
		}
		UE_LOG(LogShortcuts, Display, TEXT("%s"), *Message);
	}

	/** The tag given, or every shortcut of the network and of the level for "all". */
	static TArray<FGameplayTag> TagsFromArgs(const UShortcutSubsystem& Shortcuts, const TArray<FString>& Args)
	{
		TArray<FGameplayTag> Tags;
		if (Args.Num() == 0)
		{
			Print(TEXT("Which one? A tag, or all (see shortcut.list)."));
		}
		else if (Args[0].Equals(TEXT("all"), ESearchCase::IgnoreCase))
		{
			if (const UShortcutNetworkDefinition* Network = Shortcuts.GetNetwork())
			{
				for (const FShortcutDef& Def : Network->Shortcuts)
				{
					Tags.AddUnique(Def.Tag);
				}
			}
			for (const UShortcutComponent* Component : Shortcuts.GetPlacedShortcuts())
			{
				Tags.AddUnique(Component->ShortcutTag);
			}
		}
		else
		{
			const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(*Args[0]), false);
			if (Tag.IsValid())
			{
				Tags.Add(Tag);
			}
			else
			{
				Print(FString::Printf(TEXT("Unknown tag %s"), *Args[0]));
			}
		}
		return Tags;
	}
}

static FAutoConsoleCommandWithWorldAndArgs GShortcutListCmd(
	TEXT("shortcut.list"),
	TEXT("shortcut.list: every shortcut, its state, and whether it is placed in the level."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		const UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(World);
		if (!Shortcuts)
		{
			return;
		}
		TSet<FGameplayTag> InLevel;
		for (const UShortcutComponent* Component : Shortcuts->GetPlacedShortcuts())
		{
			InLevel.Add(Component->ShortcutTag);
		}
		TArray<FGameplayTag> Tags = ShortcutsConsole::TagsFromArgs(*Shortcuts, { TEXT("all") });
		for (const FGameplayTag& Known : Shortcuts->GetKnownShortcuts())
		{
			Tags.AddUnique(Known);
		}
		for (const FGameplayTag& Tag : Tags)
		{
			ShortcutsConsole::Print(FString::Printf(TEXT("%s | %s | %s | steps %d%s"), *Tag.ToString(), *Shortcuts->GetShortcutName(Tag).ToString(),
				*UEnum::GetValueAsString(Shortcuts->GetShortcutState(Tag)), Shortcuts->GetSteps(Tag), InLevel.Contains(Tag) ? TEXT(" | in this level") : TEXT("")));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GShortcutOpenCmd(
	TEXT("shortcut.open"),
	TEXT("shortcut.open <tag|all>: opens a shortcut."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(World))
		{
			for (const FGameplayTag& Tag : ShortcutsConsole::TagsFromArgs(*Shortcuts, Args))
			{
				Shortcuts->UnlockShortcut(Tag);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GShortcutSpotCmd(
	TEXT("shortcut.spot"),
	TEXT("shortcut.spot <tag|all>: the player knows a shortcut, still shut."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(World))
		{
			for (const FGameplayTag& Tag : ShortcutsConsole::TagsFromArgs(*Shortcuts, Args))
			{
				Shortcuts->SpotShortcut(Tag);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GShortcutBlockCmd(
	TEXT("shortcut.block"),
	TEXT("shortcut.block <tag|all>: something is in the way of a shortcut."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(World))
		{
			for (const FGameplayTag& Tag : ShortcutsConsole::TagsFromArgs(*Shortcuts, Args))
			{
				Shortcuts->SetShortcutBlocked(Tag, TEXT("Console"), true);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GShortcutUnblockCmd(
	TEXT("shortcut.unblock"),
	TEXT("shortcut.unblock <tag|all>: ends shortcut.block."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(World))
		{
			for (const FGameplayTag& Tag : ShortcutsConsole::TagsFromArgs(*Shortcuts, Args))
			{
				Shortcuts->SetShortcutBlocked(Tag, TEXT("Console"), false);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GShortcutWayCmd(
	TEXT("shortcut.way"),
	TEXT("shortcut.way [zone]: how far a zone is from the home zone now (none = every zone)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(World);
		const UShortcutNetworkDefinition* Network = Shortcuts ? Shortcuts->GetNetwork() : nullptr;
		if (!Network)
		{
			ShortcutsConsole::Print(TEXT("No shortcut network (Project Settings > Shortcuts, py shortcuts_content.py)."));
			return;
		}
		TArray<FGameplayTag> Zones = Network->GetZones();
		if (Args.Num() > 0)
		{
			Zones = { FGameplayTag::RequestGameplayTag(FName(*Args[0]), false) };
		}
		for (const FGameplayTag& Zone : Zones)
		{
			const FShortcutTravel Way = Shortcuts->GetTravel(Network->HomeZone, Zone);
			FString Taken;
			for (const FGameplayTag& Tag : Way.Shortcuts)
			{
				Taken += TEXT(" > ") + Tag.ToString();
			}
			ShortcutsConsole::Print(Way.bFound
				? FString::Printf(TEXT("%s: %.1f min (usually %.1f), crew x%.2f%s"), *Zone.ToString(), Way.Minutes, Way.UsualMinutes, Shortcuts->GetRoundTripRatio(Zone, true), *Taken)
				: FString::Printf(TEXT("%s: no way"), *Zone.ToString()));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GShortcutResetCmd(
	TEXT("shortcut.reset"),
	TEXT("shortcut.reset: every shortcut shut and forgotten."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(World))
		{
			Shortcuts->ResetAllShortcuts();
		}
	}));

#endif
