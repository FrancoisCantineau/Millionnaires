#include "LootableBodyComponent.h"
#include "Text/GameTextSettings.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "LootSystemLog.h"
#include "LootTags.h"
#include "Perception/AISense_Hearing.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "LootableBody"

ULootableBodyComponent::ULootableBodyComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void ULootableBodyComponent::BeginPlay()
{
	Super::BeginPlay();
	bSearchable = bStartsSearchable;

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	TWeakObjectPtr<ULootableBodyComponent> WeakThis(this);
	auto Bind = [&](const TArray<FName>& Names, bool bActivate)
	{
		for (const FName& Name : Names)
		{
			const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Name, /*ErrorIfNotFound*/ false);
			if (!Tag.IsValid())
			{
				continue; // The plugin that publishes it is off: nothing to listen to.
			}
			BusHandles.Emplace(Tag, Bus->SubscribeNative(Tag, this, [WeakThis, bActivate](const FEventContext& Context)
			{
				ULootableBodyComponent* Self = WeakThis.Get();
				if (Self && Context.Sender.Get() == Self->GetOwner())
				{
					Self->SetSearchable(bActivate);
				}
			}));
		}
	};
	Bind(ActivateOnEvents, true);
	Bind(DeactivateOnEvents, false);
}

void ULootableBodyComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelSearch();
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : BusHandles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	BusHandles.Reset();
	Super::EndPlay(EndPlayReason);
}

void ULootableBodyComponent::SetSearchable(bool bInSearchable)
{
	bSearchable = bInSearchable;
	GiveWayUntil = -1.0;
	if (!bSearchable)
	{
		CancelSearch();
	}
}

bool ULootableBodyComponent::HasLoot() const
{
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(GetOwner()))
	{
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			if (!Slot.IsEmpty())
			{
				return true;
			}
		}
	}
	return false;
}

void ULootableBodyComponent::Interact_Implementation(AActor* Interactor)
{
	if (!bSearchable || !Interactor || Interactor == GetOwner() || Searcher.IsValid())
	{
		return;
	}
	Searcher = Interactor;

	const FVector Location = GetBodyLocation();
	if (NoiseLoudness > 0.f)
	{
		UAISense_Hearing::ReportNoiseEvent(this, Location, NoiseLoudness, Interactor, NoiseRange, TEXT("Loot"));
	}
	Publish(LootTags::Event_Loot_Opened, Interactor, nullptr);

	if (SearchDuration > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(SearchTimer, this, &ULootableBodyComponent::FinishSearch, SearchDuration, false);
		GetWorld()->GetTimerManager().SetTimer(WatchTimer, this, &ULootableBodyComponent::WatchSearcher, 0.25f, true);
	}
	else
	{
		FinishSearch();
	}
}

FVector ULootableBodyComponent::GetBodyLocation() const
{
	// A ragdoll leaves the actor's root behind.
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	return Mesh && Mesh->IsSimulatingPhysics() ? Mesh->Bounds.Origin : GetOwner()->GetActorLocation();
}

void ULootableBodyComponent::WatchSearcher()
{
	const AActor* Who = Searcher.Get();
	if (!Who || !GetOwner() || FVector::DistSquared(Who->GetActorLocation(), GetBodyLocation()) > FMath::Square(MaxSearchDistance))
	{
		CancelSearch();
	}
}

void ULootableBodyComponent::CancelSearch()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SearchTimer);
		World->GetTimerManager().ClearTimer(WatchTimer);
	}
	Searcher.Reset();
}

void ULootableBodyComponent::FinishSearch()
{
	AActor* Who = Searcher.Get();
	CancelSearch();
	if (!Who || !bSearchable)
	{
		return;
	}
	const int32 Moved = TransferAllTo(Who);
	if (Moved == 0)
	{
		Publish(LootTags::Event_Loot_Empty, Who, nullptr);
	}
	GiveWayUntil = HasLoot() ? GetWorld()->GetTimeSeconds() + GiveWaySeconds : TNumericLimits<double>::Max();
	OnSearched.Broadcast(GetOwner(), Who);
	UE_LOG(LogLoot, Log, TEXT("%s searched %s: %d item(s) taken."), *GetNameSafe(Who), *GetNameSafe(GetOwner()), Moved);
}

int32 ULootableBodyComponent::TransferAllTo(AActor* Receiver)
{
	int32 Moved = 0;
	UItemDefinition* First = nullptr;
	for (UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(GetOwner()))
	{
		// Copy: removing changes the slots.
		const TArray<FInventorySlot> Slots = Inventory->GetSlots();
		for (const FInventorySlot& Slot : Slots)
		{
			if (Slot.IsEmpty())
			{
				continue;
			}
			UItemDefinition* Item = Slot.ItemDef;
			const int32 Added = UInventoryFunctionLibrary::AddItemToActor(Receiver, Item, Slot.Quantity);
			if (Added > 0)
			{
				Inventory->RemoveItem(Item, Added);
				Moved += Added;
				First = First ? First : Item;
			}
		}
	}
	// Always published (also when only weapons are left): Sender = body, Instigator = searcher.
	Publish(LootTags::Event_Loot_Taken, Receiver, First);
	return Moved;
}

FText ULootableBodyComponent::GetInteractionDisplayName_Implementation() const
{
	if (!bSearchable || (GetWorld() && GetWorld()->GetTimeSeconds() < GiveWayUntil))
	{
		return FText::GetEmpty();
	}
	if (Searcher.IsValid())
	{
		return GameText::Get(TEXT("Loot.Prompt.SearchingBody"), LOCTEXT("Searching", "Searching..."));
	}
	const FText Name = BodyName.IsEmpty() ? GameText::Get(TEXT("Loot.DefaultBodyName"), LOCTEXT("TheBody", "the body")) : BodyName;
	return FText::Format(GameText::Get(TEXT("Loot.Prompt.Search"), LOCTEXT("Search", "Search {0}")), Name);
}

void ULootableBodyComponent::Publish(const FGameplayTag& EventTag, AActor* Who, UObject* Payload) const
{
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus || !GetOwner())
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, GetOwner(), Who);
	Context.AdditionalTags.AddTag(LootTags::Container_Body);
	Context.Payload = Payload;
	Bus->Broadcast(EventTag, Context);
}

#undef LOCTEXT_NAMESPACE
