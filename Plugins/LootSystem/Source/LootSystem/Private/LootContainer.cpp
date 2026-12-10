#include "LootContainer.h"
#include "Text/GameTextSettings.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "LootSubsystem.h"
#include "LootSystemLog.h"
#include "LootTags.h"
#include "LootZoneProvider.h"
#include "Perception/AISense_Hearing.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "LootContainer"

ALootContainer::ALootContainer()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // only while the door moves

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(Root);

	DoorPivot = CreateDefaultSubobject<USceneComponent>(TEXT("DoorPivot"));
	DoorPivot->SetupAttachment(Root);

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(DoorPivot);

	Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
	Inventory->NumSlots = 12;

	ContainerTags.AddTag(LootTags::Container_Locker);
}

// --- Lifetime ---------------------------------------------------------------------------------

void ALootContainer::BeginPlay()
{
	// Before Super: a lock component may lock the container in its own BeginPlay.
	bLocked = bStartLocked;
	DoorClosedTransform = DoorPivot->GetRelativeTransform();

	Super::BeginPlay();

	Inventory->OnInventoryChangedDelegate.AddDynamic(this, &ALootContainer::HandleInventoryChanged);

	if (ULootSubsystem* Loot = GetLootSubsystem())
	{
		Loot->OnLootStateRestored.AddDynamic(this, &ALootContainer::HandleLootStateRestored);
		TWeakObjectPtr<ALootContainer> WeakThis(this);
		InjectionHandle = Loot->OnInjectionAdded.AddLambda([WeakThis](FName ContainerId)
		{
			ALootContainer* Self = WeakThis.Get();
			if (Self && Self->bFilled && ContainerId == Self->GetPersistentId())
			{
				Self->ReceiveInjections();
			}
		});
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGameplayEventBus* Bus = GI->GetSubsystem<UGameplayEventBus>())
		{
			TWeakObjectPtr<ALootContainer> WeakThis(this);
			BusInjectHandle = Bus->SubscribeNative(LootTags::Event_Loot_InjectItem, this, [WeakThis](const FEventContext& Context)
			{
				ALootContainer* Self = WeakThis.Get();
				if (Self && Context.Sender.Get() == Self)
				{
					if (UItemDefinition* Item = Cast<UItemDefinition>(Context.Payload.Get()))
					{
						Self->AddItemToContents(Item, 1);
					}
				}
			});
		}
	}

	LoadState();
}

void ALootContainer::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(SearchTimer);

	if (ULootSubsystem* Loot = GetLootSubsystem())
	{
		Loot->OnLootStateRestored.RemoveDynamic(this, &ALootContainer::HandleLootStateRestored);
		Loot->OnInjectionAdded.Remove(InjectionHandle);
	}
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGameplayEventBus* Bus = GI->GetSubsystem<UGameplayEventBus>())
		{
			Bus->Unsubscribe(LootTags::Event_Loot_InjectItem, BusInjectHandle);
		}
	}

	Super::EndPlay(EndPlayReason);
}

ULootSubsystem* ALootContainer::GetLootSubsystem() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<ULootSubsystem>() : nullptr;
}

FName ALootContainer::GetPersistentId() const
{
	if (!PersistentId.IsNone())
	{
		return PersistentId;
	}
	// Same id in PIE and in a packaged game.
	return FName(*UWorld::RemovePIEPrefix(GetPathName()));
}

// --- Interaction ------------------------------------------------------------------------------

void ALootContainer::Interact_Implementation(AActor* Interactor)
{
	if (bLocked)
	{
		if (LockedSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, LockedSound, GetActorLocation());
		}
		ReceiveLockedAttempt(Interactor);
		Publish(LootTags::Event_Loot_Locked, Interactor);
		return;
	}

	switch (State)
	{
	case ELootContainerState::Closed:
		OpenContainer(Interactor);
		break;
	case ELootContainerState::Searching:
		break;
	case ELootContainerState::Open:
		if (!IsEmpty())
		{
			TakeAll(Interactor);
		}
		else if (bCanCloseWhenEmpty)
		{
			CloseContainer();
		}
		break;
	}
}

FText ALootContainer::GetContainerDisplayName() const
{
	return ContainerName.IsEmpty() ? GameText::Get(TEXT("Loot.DefaultContainerName"), LOCTEXT("DefaultName", "Locker")) : ContainerName;
}

FText ALootContainer::GetInteractionDisplayName_Implementation() const
{
	const FText Name = GetContainerDisplayName();
	if (bLocked)
	{
		return FText::Format(GameText::Get(TEXT("Loot.Prompt.Locked"), LOCTEXT("PromptLocked", "{0} (locked)")), Name);
	}

	switch (State)
	{
	case ELootContainerState::Closed:
		return bOpenedOnce
			? FText::Format(GameText::Get(TEXT("Loot.Prompt.Open"), LOCTEXT("PromptOpen", "Open {0}")), Name)
			: FText::Format(GameText::Get(TEXT("Loot.Prompt.Search"), LOCTEXT("PromptSearch", "Search {0}")), Name);
	case ELootContainerState::Searching:
		return GameText::Get(TEXT("Loot.Prompt.Searching"), LOCTEXT("PromptSearching", "Searching..."));
	case ELootContainerState::Open:
		if (!IsEmpty())
		{
			return FText::Format(GameText::Get(TEXT("Loot.Prompt.Take"), LOCTEXT("PromptTake", "Take: {0}")), ULootLibrary::DescribeDrops(GetContents()));
		}
		return bCanCloseWhenEmpty
			? FText::Format(GameText::Get(TEXT("Loot.Prompt.CloseEmpty"), LOCTEXT("PromptCloseEmpty", "Close {0} (empty)")), Name)
			: FText::Format(GameText::Get(TEXT("Loot.Prompt.Empty"), LOCTEXT("PromptEmpty", "{0} (empty)")), Name);
	}
	return Name;
}

void ALootContainer::ApplyLockState_Implementation(bool bNewLocked, AActor* LockInstigator)
{
	if (bLocked == bNewLocked)
	{
		return;
	}
	bLocked = bNewLocked;
	if (bLocked && State != ELootContainerState::Closed)
	{
		CloseContainer();
	}
}

// --- Open / search / take ---------------------------------------------------------------------

void ALootContainer::OpenContainer(AActor* Interactor)
{
	if (bLocked || State != ELootContainerState::Closed)
	{
		return;
	}

	FillIfNeeded();

	State = ELootContainerState::Searching;
	Searcher = Interactor;
	bOpenedOnce = true;
	SetDoorTarget(1.f, false);

	const FVector Location = GetActorLocation();
	if (OpenSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, OpenSound, Location);
	}
	if (SearchSound && SearchDuration > 0.f)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SearchSound, Location);
	}
	if (NoiseLoudness > 0.f)
	{
		// Rummaging is not silent: creatures with hearing may come and look.
		UAISense_Hearing::ReportNoiseEvent(this, Location, NoiseLoudness, Interactor, NoiseRange, NoiseTag);
	}

	Publish(LootTags::Event_Loot_Opened, Interactor);
	OnOpened.Broadcast(this, Interactor);

	if (SearchDuration > 0.f)
	{
		GetWorldTimerManager().SetTimer(SearchTimer, this, &ALootContainer::FinishSearch, SearchDuration, false);
	}
	else
	{
		FinishSearch();
	}
}

void ALootContainer::FinishSearch()
{
	State = ELootContainerState::Open;
	AActor* Interactor = Searcher.Get();
	const bool bFoundSomething = !IsEmpty();

	ReceiveSearched(Interactor, bFoundSomething);
	OnSearched.Broadcast(this, Interactor);
	if (!bFoundSomething)
	{
		Publish(LootTags::Event_Loot_Empty, Interactor);
	}
	SaveState();
}

void ALootContainer::CloseContainer()
{
	if (State == ELootContainerState::Closed)
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(SearchTimer);
	State = ELootContainerState::Closed;
	SetDoorTarget(0.f, false);
	if (CloseSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, CloseSound, GetActorLocation());
	}
	SaveState();
}

int32 ALootContainer::TakeAll(AActor* Taker)
{
	if (!Taker || State != ELootContainerState::Open)
	{
		return 0;
	}

	// Copy first: removing items changes the slots we iterate.
	const TArray<FInventorySlot> Slots = Inventory->GetSlots();
	int32 Moved = 0;
	UItemDefinition* FirstTaken = nullptr;
	bRestoring = true; // one save at the end, not one per slot
	for (const FInventorySlot& Slot : Slots)
	{
		if (Slot.IsEmpty())
		{
			continue;
		}
		const int32 Added = UInventoryFunctionLibrary::AddItemToActor(Taker, Slot.ItemDef, Slot.Quantity);
		if (Added > 0)
		{
			Inventory->RemoveItem(Slot.ItemDef, Added);
			Moved += Added;
			FirstTaken = FirstTaken ? FirstTaken : Slot.ItemDef.Get();
		}
	}
	bRestoring = false;

	if (Moved > 0)
	{
		if (TakeSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, TakeSound, GetActorLocation());
		}
		Publish(LootTags::Event_Loot_Taken, Taker, FirstTaken);
		OnItemsTaken.Broadcast(this, Taker);
	}
	SaveState();
	return Moved;
}

// --- Contents ---------------------------------------------------------------------------------

void ALootContainer::FillIfNeeded()
{
	if (bFilled)
	{
		return;
	}
	bRestoring = true;
	RollContents();
	bFilled = true;
	ReceiveInjections();
	bRestoring = false;
	SaveState();
}

void ALootContainer::RollContents()
{
	FRandomStream Stream = ULootLibrary::MakeStream(-1);
	TArray<FLootDrop> Drops;

	if (Stream.FRand() >= EmptyChance)
	{
		bool bFromZone = false;
		ULootSubsystem* Loot = GetLootSubsystem();
		UObject* Provider = (bUseZoneDistribution && Loot) ? Loot->GetZoneProvider() : nullptr;
		if (Provider)
		{
			FLootQuery Query;
			Query.Zone = Zone;
			Query.ContainerTags = ContainerTags;
			Query.Location = GetActorLocation();
			Query.Container = this;
			if (!Query.Zone.IsValid())
			{
				Query.Zone = ILootZoneProvider::Execute_ResolveZone(Provider, Query);
				Zone = Query.Zone;
			}

			TArray<FLootCandidate> Candidates;
			if (ILootZoneProvider::Execute_GetLootCandidates(Provider, Query, Candidates) && Candidates.Num() > 0)
			{
				const int32 MinRolls = FMath::Max(0, ZoneRolls.X);
				const int32 Rolls = Stream.RandRange(MinRolls, FMath::Max(MinRolls, ZoneRolls.Y));
				TArray<FLootDrop> Wanted;
				ULootLibrary::RollCandidateList(Candidates, Rolls, 0.f, Stream, Wanted);
				for (const FLootDrop& Drop : Wanted)
				{
					const int32 Granted = ILootZoneProvider::Execute_ReserveLoot(Provider, Query, Drop.Item, Drop.Quantity);
					ULootLibrary::AddDrop(Drops, Drop.Item, FMath::Clamp(Granted, 0, Drop.Quantity));
				}
				bFromZone = true;
			}
		}

		if (!bFromZone && LootTable)
		{
			ULootLibrary::RollTable(LootTable, ContainerTags, Stream, Drops);
		}
	}

	for (const FLootDrop& Fixed : FixedItems)
	{
		ULootLibrary::AddDrop(Drops, Fixed.Item, Fixed.Quantity);
	}

	for (const FLootDrop& Drop : Drops)
	{
		const int32 Added = Inventory->AddItem(Drop.Item, Drop.Quantity);
		if (Added < Drop.Quantity)
		{
			UE_LOG(LogLoot, Warning, TEXT("%s: no room for %d x %s (raise Inventory NumSlots)."), *GetName(), Drop.Quantity - Added, *GetNameSafe(Drop.Item));
		}
	}
}

void ALootContainer::ReceiveInjections()
{
	ULootSubsystem* Loot = GetLootSubsystem();
	if (!Loot)
	{
		return;
	}
	for (const FLootSavedStack& Stack : Loot->ConsumeInjections(GetPersistentId()))
	{
		if (UItemDefinition* Item = Cast<UItemDefinition>(Stack.Item.TryLoad()))
		{
			Inventory->AddItem(Item, Stack.Quantity);
		}
	}
	SaveState();
}

void ALootContainer::AddItemToContents(UItemDefinition* Item, int32 Quantity)
{
	if (!Item || Quantity <= 0)
	{
		return;
	}
	FillIfNeeded();
	Inventory->AddItem(Item, Quantity);
	SaveState();
}

bool ALootContainer::IsEmpty() const
{
	for (const FInventorySlot& Slot : Inventory->GetSlots())
	{
		if (!Slot.IsEmpty())
		{
			return false;
		}
	}
	return true;
}

TArray<FLootDrop> ALootContainer::GetContents() const
{
	TArray<FLootDrop> Drops;
	for (const FInventorySlot& Slot : Inventory->GetSlots())
	{
		if (!Slot.IsEmpty())
		{
			ULootLibrary::AddDrop(Drops, Slot.ItemDef, Slot.Quantity);
		}
	}
	return Drops;
}

// --- Door motion ------------------------------------------------------------------------------

void ALootContainer::SetDoorTarget(float Target, bool bInstant)
{
	DoorTarget = Target;
	if (bInstant || Motion == ELootContainerMotion::None)
	{
		DoorAlpha = Target;
		ApplyDoorAlpha();
		SetActorTickEnabled(false);
		return;
	}
	SetActorTickEnabled(!FMath::IsNearlyEqual(DoorAlpha, DoorTarget));
}

void ALootContainer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	DoorAlpha = FMath::FInterpConstantTo(DoorAlpha, DoorTarget, DeltaSeconds, 1.f / FMath::Max(0.05f, OpenDuration));
	ApplyDoorAlpha();
	if (FMath::IsNearlyEqual(DoorAlpha, DoorTarget))
	{
		SetActorTickEnabled(false);
	}
}

void ALootContainer::ApplyDoorAlpha()
{
	const float Eased = FMath::InterpEaseInOut(0.f, 1.f, FMath::Clamp(DoorAlpha, 0.f, 1.f), 2.f);
	switch (Motion)
	{
	case ELootContainerMotion::Hinge:
	{
		const FRotator Delta(OpenRotation.Pitch * Eased, OpenRotation.Yaw * Eased, OpenRotation.Roll * Eased);
		DoorPivot->SetRelativeRotation(DoorClosedTransform.GetRotation() * Delta.Quaternion());
		break;
	}
	case ELootContainerMotion::Slide:
		DoorPivot->SetRelativeLocation(DoorClosedTransform.GetLocation() + OpenOffset * Eased);
		break;
	default:
		break;
	}
}

// --- Memory -----------------------------------------------------------------------------------

void ALootContainer::HandleInventoryChanged()
{
	SaveState();
}

void ALootContainer::SaveState()
{
	if (!bRememberState || bRestoring)
	{
		return;
	}
	ULootSubsystem* Loot = GetLootSubsystem();
	if (!Loot)
	{
		return;
	}

	FLootContainerState Saved;
	Saved.bFilled = bFilled;
	Saved.bOpened = bOpenedOnce;
	for (const FLootDrop& Drop : GetContents())
	{
		FLootSavedStack& Stack = Saved.Contents.AddDefaulted_GetRef();
		Stack.Item = FSoftObjectPath(Drop.Item.Get());
		Stack.Quantity = Drop.Quantity;
	}
	Loot->StoreContainerState(GetPersistentId(), Saved);
}

void ALootContainer::LoadState()
{
	ULootSubsystem* Loot = GetLootSubsystem();
	if (!bRememberState || !Loot)
	{
		return;
	}

	FLootContainerState Saved;
	const bool bKnown = Loot->FindContainerState(GetPersistentId(), Saved);

	bRestoring = true;
	for (int32 Index = 0; Index < Inventory->GetSlots().Num(); ++Index)
	{
		Inventory->ClearSlot(Index);
	}
	GetWorldTimerManager().ClearTimer(SearchTimer);

	if (bKnown && Saved.bFilled)
	{
		bFilled = true;
		bOpenedOnce = Saved.bOpened;
		for (const FLootSavedStack& Stack : Saved.Contents)
		{
			if (UItemDefinition* Item = Cast<UItemDefinition>(Stack.Item.TryLoad()))
			{
				Inventory->AddItem(Item, Stack.Quantity);
			}
		}
		// Left as the player left it: open containers stay open.
		State = Saved.bOpened ? ELootContainerState::Open : ELootContainerState::Closed;
	}
	else
	{
		// Never filled (or new game): rolled at the next opening.
		bFilled = false;
		bOpenedOnce = false;
		State = ELootContainerState::Closed;
	}
	SetDoorTarget(State == ELootContainerState::Open ? 1.f : 0.f, true);
	bRestoring = false;
}

void ALootContainer::HandleLootStateRestored()
{
	LoadState();
}

void ALootContainer::Publish(const FGameplayTag& EventTag, AActor* EventInstigator, UObject* Payload)
{
	UGameInstance* GI = GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, this, EventInstigator);
	Context.Payload = Payload;
	Context.AdditionalTags = ContainerTags;
	if (Zone.IsValid())
	{
		Context.AdditionalTags.AddTag(Zone);
	}
	Bus->Broadcast(EventTag, Context);
}

#undef LOCTEXT_NAMESPACE
