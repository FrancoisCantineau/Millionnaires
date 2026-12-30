#include "BagScreenSubsystem.h"

#include "BagScreenSettings.h"
#include "BagScreenWidget.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Input/PlayerDevice.h"
#include "InputAction.h"
#include "Interfaces/ActionGateInterface.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "NativeGameplayTags.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "BagScreen"

DEFINE_LOG_CATEGORY_STATIC(LogBagScreen, Log, All);

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Bag_OpenInput, "Action.Inventory.Open");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Bag_Opened, "Event.Bag.Opened");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Bag_Closed, "Event.Bag.Closed");

UBagScreenSubsystem* UBagScreenSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBagScreenSubsystem>() : nullptr;
}

bool UBagScreenSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBagScreenSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// On a timer: the player may change bodies.
	InWorld.GetTimerManager().SetTimer(EnsureTimer, FTimerDelegate::CreateUObject(this, &UBagScreenSubsystem::EnsurePlayerComponent), 0.5f, true, 0.1f);

	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	if (!Bus)
	{
		return;
	}
	for (const FName& EventName : GetDefault<UBagScreenSettings>()->CloseOnEvents)
	{
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(EventName, false);
		if (!Tag.IsValid())
		{
			continue; // the plugin that publishes it is off
		}
		CloseHandles.Emplace(Tag, Bus->SubscribeNative(Tag, this, [this](const FEventContext& Context)
		{
			const AActor* User = BagUser.Get();
			if (User && (Context.Sender.Get() == User || Context.Instigator.Get() == User))
			{
				Close();
			}
		}));
	}
}

void UBagScreenSubsystem::Deinitialize()
{
	Close();
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Entry : CloseHandles)
		{
			Bus->Unsubscribe(Entry.Key, Entry.Value);
		}
	}
	CloseHandles.Reset();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(EnsureTimer);
	}
	Super::Deinitialize();
}

APlayerController* UBagScreenSubsystem::GetPlayer() const
{
	const UWorld* World = GetWorld();
	APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	return Player && Player->IsLocalController() ? Player : nullptr;
}

APawn* UBagScreenSubsystem::GetUser() const
{
	const APlayerController* Player = GetPlayer();
	APawn* User = BagUser.Get();
	return Player && User && Player->GetPawn() == User ? User : nullptr;
}

void UBagScreenSubsystem::EnsurePlayerComponent()
{
	const APlayerController* Player = GetPlayer();
	APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (!Pawn || Pawn->FindComponentByClass<UBagInputComponent>())
	{
		return;
	}
	UBagInputComponent* Added = NewObject<UBagInputComponent>(Pawn, TEXT("BagInput"));
	Pawn->AddInstanceComponent(Added);
	Added->RegisterComponent();
}

void UBagScreenSubsystem::ReadOpenKeys(const APlayerController& Player)
{
	OpenKeys.Reset();
	const UInputAction* Action = GetDefault<UBagScreenSettings>()->OpenAction.LoadSynchronous();
	const ULocalPlayer* LocalPlayer = Player.GetLocalPlayer();
	const UEnhancedInputLocalPlayerSubsystem* Input = LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (Input && Action)
	{
		OpenKeys = Input->QueryKeysMappedToAction(Action);
	}
}

// ---- Opening, closing ----

bool UBagScreenSubsystem::Open()
{
	if (Widget)
	{
		return true;
	}
	APlayerController* Player = GetPlayer();
	APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	// The mouse on screen: a terminal, a workbench, the Dispatch.
	if (!Pawn || Player->ShouldShowMouseCursor() || UInventoryFunctionLibrary::GetActorInventories(Pawn).IsEmpty())
	{
		return false;
	}
	const UBagScreenSettings* Settings = GetDefault<UBagScreenSettings>();
	UClass* WidgetClass = Settings->WidgetClass.IsNull() ? nullptr : Settings->WidgetClass.LoadSynchronous();
	Widget = CreateWidget<UBagScreenWidget>(Player, WidgetClass ? WidgetClass : UBagScreenWidget::StaticClass());
	if (!Widget)
	{
		return false;
	}
	BagUser = Pawn;
	ReadOpenKeys(*Player);
	Widget->SetIsFocusable(true);
	Widget->Start(this);
	Widget->AddToViewport(Settings->ZOrder);
	PlayerDevice::SetScreenReadsGamepad(Widget, true);

	// Keys held now will be released in the screen: the game must not keep them down.
	Player->FlushPressedKeys();
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Widget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Player->SetInputMode(InputMode);
	Player->SetShowMouseCursor(true);

	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->PublishEvent(TAG_Event_Bag_Opened, Pawn, Pawn);
	}
	return true;
}

void UBagScreenSubsystem::Close()
{
	if (!Widget)
	{
		return;
	}
	Widget->RemoveFromParent();
	PlayerDevice::SetScreenReadsGamepad(Widget, false);
	Widget = nullptr;
	APawn* User = BagUser.Get();
	BagUser.Reset();
	if (APlayerController* Player = GetPlayer())
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->SetShowMouseCursor(false);
	}
	if (UGameplayEventBus* Bus = User ? UGameplayEventBus::Get(this) : nullptr)
	{
		Bus->PublishEvent(TAG_Event_Bag_Closed, User, User);
	}
}

// ---- What is in it ----

TArray<FBagEntry> UBagScreenSubsystem::GatherEntries(AActor& User) const
{
	TArray<FBagEntry> Entries;
	OnGather.Broadcast(User, Entries);
	for (UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(&User))
	{
		const TArray<FInventorySlot>& Slots = Inventory->GetSlots();
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			const FInventorySlot& Slot = Slots[Index];
			if (Slot.IsEmpty())
			{
				continue;
			}
			FBagEntry& Entry = Entries.AddDefaulted_GetRef();
			Entry.Inventory = Inventory;
			Entry.SlotIndex = Index;
			Entry.Item = Slot.ItemDef.Get();
			Entry.Quantity = Slot.Quantity;
			Entry.Name = Slot.ItemDef->DisplayName;
			Entry.Description = Slot.ItemDef->Description;
			if (Slot.Quantity > 1)
			{
				Entry.Note = FText::Format(GameText::Get(TEXT("Bag.Quantity"), LOCTEXT("Quantity", "x{0}")), FText::AsNumber(Slot.Quantity));
			}
		}
	}
	for (FBagEntry& Entry : Entries)
	{
		OnDescribe.Broadcast(User, Entry);
		Entry.Actions.StableSort([](const FBagAction& A, const FBagAction& B) { return A.Order < B.Order; });
	}
	return Entries;
}

void UBagScreenSubsystem::CountSlots(const AActor& User, int32& OutUsed, int32& OutTotal)
{
	OutUsed = 0;
	OutTotal = 0;
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(&User))
	{
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			OutUsed += Slot.IsEmpty() ? 0 : 1;
			++OutTotal;
		}
	}
}

FText UBagScreenSubsystem::Perform(const FBagEntry& Entry, FName ActionId)
{
	const FBagAction* Action = Entry.FindAction(ActionId);
	if (!Action || !Action->Run || !Entry.IsStillThere())
	{
		return FText::GetEmpty();
	}
	return Action->bEnabled ? Action->Run() : Action->Help;
}

// ---- The key ----

UBagInputComponent::UBagInputComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBagInputComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	if (Tag != TAG_Bag_OpenInput || !Press.IsNewPress(TriggerEvent) || !IActionGateInterface::CanActorPerform(GetOwner(), Tag))
	{
		return;
	}
	if (UBagScreenSubsystem* Bag = UBagScreenSubsystem::Get(this))
	{
		Bag->Open();
	}
}

// ---- Console ----

#if !UE_BUILD_SHIPPING

static FAutoConsoleCommandWithWorldAndArgs GBagOpenCmd(
	TEXT("bag.open"),
	TEXT("bag.open: opens the bag, or closes it."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UBagScreenSubsystem* Bag = UBagScreenSubsystem::Get(World))
		{
			if (Bag->IsOpen())
			{
				Bag->Close();
			}
			else if (!Bag->Open())
			{
				UE_LOG(LogBagScreen, Warning, TEXT("bag.open: no player, no inventory on it, or another screen is open."));
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GBagListCmd(
	TEXT("bag.list"),
	TEXT("bag.list: what the player carries and what can be done with it."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		const UBagScreenSubsystem* Bag = UBagScreenSubsystem::Get(World);
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = Player ? Player->GetPawn() : nullptr;
		if (!Bag || !Pawn)
		{
			return;
		}
		int32 Used = 0;
		int32 Total = 0;
		UBagScreenSubsystem::CountSlots(*Pawn, Used, Total);
		UE_LOG(LogBagScreen, Display, TEXT("%d / %d slots"), Used, Total);
		for (const FBagEntry& Entry : Bag->GatherEntries(*Pawn))
		{
			FString Actions;
			for (const FBagAction& Action : Entry.Actions)
			{
				Actions += FString::Printf(TEXT(" [%s%s]"), *Action.Id.ToString(), Action.bEnabled ? TEXT("") : TEXT(": no"));
			}
			UE_LOG(LogBagScreen, Display, TEXT("%s %s%s"), *Entry.Name.ToString(), *Entry.Note.ToString(), *Actions);
		}
	}));

#endif

#undef LOCTEXT_NAMESPACE
