#include "ServiceItemTasks.h"

#include "Components/AudioComponent.h"
#include "Consumable/ConsumableConfig.h"
#include "Consumable/ConsumableEffect.h"
#include "Consumable/ConsumableInterface.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "ServiceAutomataLog.h"
#include "ServiceAutomatonComponent.h"
#include "ServiceMess.h"
#include "ServiceSpot.h"
#include "ServiceSubsystem.h"
#include "Sound/SoundBase.h"

// --- Give Item --------------------------------------------------------------------------------

EServiceTaskStatus UServiceTask_GiveItem::StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	if (!Item || !Requester)
	{
		return EServiceTaskStatus::Failed;
	}
	if (UInventoryFunctionLibrary::GetActorRoomForItem(Requester, Item) < Quantity)
	{
		Automaton->SayRandom(NoRoomLines);
		return EServiceTaskStatus::Failed;
	}
	const int32 Given = UInventoryFunctionLibrary::AddItemToActor(Requester, Item, Quantity);
	return Given > 0 ? EServiceTaskStatus::Succeeded : EServiceTaskStatus::Failed;
}

FString UServiceTask_GiveItem::Describe() const
{
	return FString::Printf(TEXT("GiveItem %s x%d"), *GetNameSafe(Item), Quantity);
}

// --- Apply Consumable -------------------------------------------------------------------------

EServiceTaskStatus UServiceTask_ApplyConsumable::StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	if (!Consumable || !Requester)
	{
		return EServiceTaskStatus::Failed;
	}
	const FConsumableContext Context(Requester);
	bool bAnyApplied = false;
	for (UConsumableEffect* Effect : Consumable->Effects)
	{
		if (Effect && Effect->CanApplyEffect(Context))
		{
			bAnyApplied |= Effect->ApplyEffect(Context) == EConsumableResult::Success;
		}
	}
	if (!bAnyApplied)
	{
		Automaton->SayRandom(NoEffectLines);
		return EServiceTaskStatus::Failed;
	}
	return EServiceTaskStatus::Succeeded;
}

// --- Transfer Items ---------------------------------------------------------------------------

AActor* UServiceTask_TransferItems::ResolveHolder(EServiceItemHolder Holder, UServiceAutomatonComponent* Automaton, AActor* Requester) const
{
	switch (Holder)
	{
	case EServiceItemHolder::Requester:
		return Requester;
	case EServiceItemHolder::Automaton:
		return Automaton->GetOwner();
	case EServiceItemHolder::Spot:
	default:
	{
		const UServiceSubsystem* Service = UServiceSubsystem::Get(Automaton);
		const UServiceSpotComponent* Spot = Service ? Service->FindSpot(SpotTag, Automaton->GetAutomatonLocation()) : nullptr;
		return Spot ? Spot->GetOwner() : nullptr;
	}
	}
}

EServiceTaskStatus UServiceTask_TransferItems::StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	AActor* SourceActor = ResolveHolder(Source, Automaton, Requester);
	AActor* DestinationActor = ResolveHolder(Destination, Automaton, Requester);
	if (!SourceActor || !DestinationActor || SourceActor == DestinationActor || ItemCategories.IsEmpty())
	{
		UE_LOG(LogServiceAutomata, Verbose, TEXT("%s: Transfer Items has no source, destination or categories"), *GetNameSafe(Automaton->GetOwner()));
		Automaton->SayRandom(NothingLines);
		return EServiceTaskStatus::Failed;
	}

	const TArray<UInventoryComponent*> Sources = UInventoryFunctionLibrary::GetActorInventories(SourceActor);
	const TArray<UInventoryComponent*> Destinations = UInventoryFunctionLibrary::GetActorInventories(DestinationActor);
	int32 Budget = MaxUnits > 0 ? MaxUnits : MAX_int32;
	int32 Moved = 0;

	for (UInventoryComponent* FromInventory : Sources)
	{
		if (!FromInventory)
		{
			continue;
		}
		// Copy: the slots change while moving.
		const TArray<FInventorySlot> Slots = FromInventory->GetSlots();
		for (const FInventorySlot& Slot : Slots)
		{
			if (Budget <= 0)
			{
				break;
			}
			if (Slot.IsEmpty() || !Slot.ItemDef->Categories.HasAny(ItemCategories))
			{
				continue;
			}
			int32 Wanted = FMath::Min(Slot.Quantity, Budget);
			for (UInventoryComponent* ToInventory : Destinations)
			{
				if (!ToInventory || Wanted <= 0)
				{
					continue;
				}
				const int32 Done = UInventoryFunctionLibrary::TransferItem(FromInventory, ToInventory, Slot.ItemDef, Wanted);
				Wanted -= Done;
				Budget -= Done;
				Moved += Done;
			}
		}
	}

	if (Moved <= 0)
	{
		Automaton->SayRandom(NothingLines);
		return EServiceTaskStatus::Failed;
	}
	return EServiceTaskStatus::Succeeded;
}

// --- Clean Mess -------------------------------------------------------------------------------

bool UServiceTask_CleanMess::GoToNextMess(UServiceAutomatonComponent* Automaton)
{
	ReleaseMess(Automaton);
	UServiceSubsystem* Service = UServiceSubsystem::Get(Automaton);
	UServiceMessComponent* Next = Service ? Service->FindNearestMess(Automaton->GetAutomatonLocation(), SearchRadius, Automaton) : nullptr;
	if (!Next || !Next->Claim(Automaton))
	{
		return false;
	}
	Mess = Next;
	bScrubbing = false;
	Elapsed = 0.f;
	const FVector Goal = Next->GetOwner()->GetActorLocation();
	if (!Automaton->CanMove())
	{
		// A machine only cleans what is within reach.
		if (FVector::DistSquared(Goal, Automaton->GetAutomatonLocation()) > FMath::Square(AcceptRadius * 3.f))
		{
			ReleaseMess(Automaton);
			return false;
		}
		return true;
	}
	return Automaton->MoveToLocation(Goal, AcceptRadius);
}

void UServiceTask_CleanMess::ReleaseMess(UServiceAutomatonComponent* Automaton)
{
	if (UServiceMessComponent* Current = Mess.Get())
	{
		Current->Release(Automaton);
	}
	Mess.Reset();
}

EServiceTaskStatus UServiceTask_CleanMess::StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	Cleaned = 0;
	return GoToNextMess(Automaton) ? EServiceTaskStatus::Running : EServiceTaskStatus::Failed;
}

EServiceTaskStatus UServiceTask_CleanMess::TickTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester, float DeltaSeconds)
{
	UServiceMessComponent* Current = Mess.Get();
	if (!Current || !Current->IsDirty())
	{
		// Cleaned by someone else, or gone.
		if (Audio)
		{
			Audio->Stop();
			Audio = nullptr;
		}
		if (Cleaned < MaxMesses && GoToNextMess(Automaton))
		{
			return EServiceTaskStatus::Running;
		}
		return Cleaned > 0 ? EServiceTaskStatus::Succeeded : EServiceTaskStatus::Failed;
	}

	if (!bScrubbing)
	{
		Elapsed += DeltaSeconds;
		const FVector Goal = Current->GetOwner()->GetActorLocation();
		const bool bThere = FVector::DistSquared2D(Goal, Automaton->GetAutomatonLocation()) <= FMath::Square(AcceptRadius + 60.f);
		if (!bThere && Automaton->CanMove())
		{
			if (Elapsed > 60.f || (!Automaton->IsMoving() && !Automaton->MoveToLocation(Goal, AcceptRadius)))
			{
				ReleaseMess(Automaton);
				return Cleaned > 0 ? EServiceTaskStatus::Succeeded : EServiceTaskStatus::Failed;
			}
			return EServiceTaskStatus::Running;
		}
		Automaton->StopMoving();
		Automaton->FaceLocation(Goal);
		bScrubbing = true;
		TimeLeft = ScrubSeconds >= 0.f ? ScrubSeconds : Current->CleanSeconds;
		AActor* Owner = Automaton->GetOwner();
		if (ScrubSound && Owner && Owner->GetRootComponent())
		{
			Audio = UGameplayStatics::SpawnSoundAttached(ScrubSound, Owner->GetRootComponent());
		}
		return EServiceTaskStatus::Running;
	}

	TimeLeft -= DeltaSeconds;
	if (TimeLeft > 0.f)
	{
		return EServiceTaskStatus::Running;
	}
	if (Audio)
	{
		Audio->Stop();
		Audio = nullptr;
	}
	Current->Clean(Automaton->GetOwner());
	Mess.Reset();
	++Cleaned;
	if (Cleaned < MaxMesses && GoToNextMess(Automaton))
	{
		return EServiceTaskStatus::Running;
	}
	return EServiceTaskStatus::Succeeded;
}

void UServiceTask_CleanMess::AbortTask_Implementation(UServiceAutomatonComponent* Automaton)
{
	if (Audio)
	{
		Audio->Stop();
		Audio = nullptr;
	}
	ReleaseMess(Automaton);
	Automaton->StopMoving();
}
