#include "AccessLockComponent.h"
#include "Text/GameTextSettings.h"

#include "AccessControlTags.h"
#include "AccessSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "KeyItemFragment.h"
#include "Kismet/GameplayStatics.h"
#include "LockableInterface.h"
#include "Perception/AISense_Hearing.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "AccessLock"

namespace
{
	constexpr float ForceTickSeconds = 0.25f;
}

UAccessLockComponent::UAccessLockComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	ForceToolCategory = AccessControlTags::Item_Tool_Crowbar;
}

// --- Lifetime ---------------------------------------------------------------------------------

void UAccessLockComponent::BeginPlay()
{
	Super::BeginPlay();

	UAccessSubsystem* Access = GetAccessSubsystem();
	if (Access)
	{
		Access->OnAccessRestored.AddDynamic(this, &UAccessLockComponent::HandleAccessRestored);
	}

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		TWeakObjectPtr<UAccessLockComponent> WeakThis(this);
		for (const FGameplayTag& EventTag : UnlockOnEvents)
		{
			const FDelegateHandle Handle = Bus->SubscribeNative(EventTag, this, [WeakThis](const FEventContext& Context)
			{
				UAccessLockComponent* Self = WeakThis.Get();
				if (Self && Self->bLocked && (Self->bAnySender || Context.Sender.Get() == Self->GetOwner()))
				{
					Self->Unlock(Context.Instigator.Get(), AccessControlTags::Access_Method_Remote);
				}
			});
			BusHandles.Emplace(EventTag, Handle);
		}
	}

	HandleAccessRestored();
}

void UAccessLockComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ForceTimer);
	}
	if (UAccessSubsystem* Access = GetAccessSubsystem())
	{
		Access->OnAccessRestored.RemoveDynamic(this, &UAccessLockComponent::HandleAccessRestored);
	}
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

void UAccessLockComponent::HandleAccessRestored()
{
	const UAccessSubsystem* Access = GetAccessSubsystem();
	const bool bRemembered = !bRelockable && Access && Access->IsMarkedUnlocked(GetPersistentId());
	bLocked = bStartLocked && !bRemembered;
	ApplyToOwner(nullptr);
}

UAccessSubsystem* UAccessLockComponent::GetAccessSubsystem() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UAccessSubsystem>() : nullptr;
}

FName UAccessLockComponent::GetPersistentId() const
{
	if (!PersistentId.IsNone())
	{
		return PersistentId;
	}
	const AActor* Owner = GetOwner();
	return Owner ? FName(*UWorld::RemovePIEPrefix(Owner->GetPathName())) : NAME_None;
}

void UAccessLockComponent::ApplyToOwner(AActor* ByWho)
{
	ILockableInterface::SetObjectLocked(GetOwner(), bLocked, ByWho);
}

// --- Means ------------------------------------------------------------------------------------

UItemDefinition* UAccessLockComponent::FindKeyFor(const AActor* Actor) const
{
	if (!Actor || !RequiredKey.IsValid())
	{
		return nullptr;
	}
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Actor))
	{
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			if (Slot.IsEmpty())
			{
				continue;
			}
			const UKeyItemFragment* Key = Slot.ItemDef->FindFragment<UKeyItemFragment>();
			if (Key && Key->Opens(RequiredKey))
			{
				return Slot.ItemDef;
			}
		}
	}
	return nullptr;
}

UItemDefinition* UAccessLockComponent::FindForceToolFor(const AActor* Actor) const
{
	if (!Actor || !ForceToolCategory.IsValid())
	{
		return nullptr;
	}
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Actor))
	{
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			if (!Slot.IsEmpty() && Slot.ItemDef->Categories.HasTag(ForceToolCategory))
			{
				return Slot.ItemDef;
			}
		}
	}
	return nullptr;
}

bool UAccessLockComponent::KnowsCode() const
{
	const UAccessSubsystem* Access = GetAccessSubsystem();
	return CodeKnowledge.IsValid() && Access && Access->Knows(CodeKnowledge);
}

// --- Interaction ------------------------------------------------------------------------------

void UAccessLockComponent::Interact_Implementation(AActor* Interactor)
{
	if (!bLocked || bForcing)
	{
		return;
	}

	if (UItemDefinition* Key = FindKeyFor(Interactor))
	{
		if (bConsumeKey)
		{
			for (UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Interactor))
			{
				if (Inventory->RemoveItem(Key, 1) > 0)
				{
					break;
				}
			}
		}
		Unlock(Interactor, AccessControlTags::Access_Method_Key);
		return;
	}

	if (KnowsCode())
	{
		Unlock(Interactor, AccessControlTags::Access_Method_Code);
		return;
	}

	if (FindForceToolFor(Interactor))
	{
		bForcing = true;
		ForceElapsed = 0.f;
		Forcer = Interactor;
		if (ForceSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, ForceSound, GetOwner()->GetActorLocation());
		}
		Publish(AccessControlTags::Event_Access_Forcing, Interactor);
		GetWorld()->GetTimerManager().SetTimer(ForceTimer, this, &UAccessLockComponent::ForceTick, ForceTickSeconds, true, 0.f);
		return;
	}

	if (DeniedSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeniedSound, GetOwner()->GetActorLocation());
	}
	OnAccessDenied.Broadcast(true, Interactor);
	Publish(AccessControlTags::Event_Access_Denied, Interactor);
}

void UAccessLockComponent::ForceTick()
{
	AActor* Who = Forcer.Get();
	AActor* Owner = GetOwner();
	if (!Who || !Owner)
	{
		bForcing = false;
		GetWorld()->GetTimerManager().ClearTimer(ForceTimer);
		return;
	}

	// One noise per second, not per tick.
	const bool bNoiseNow = FMath::FloorToInt(ForceElapsed) != FMath::FloorToInt(ForceElapsed + ForceTickSeconds) || ForceElapsed <= 0.f;
	if (bNoiseNow && ForceNoiseLoudness > 0.f)
	{
		UAISense_Hearing::ReportNoiseEvent(this, Owner->GetActorLocation(), ForceNoiseLoudness, Who, ForceNoiseRange, TEXT("ForceLock"));
	}

	ForceElapsed += ForceTickSeconds;
	// Walking away interrupts.
	if (FVector::DistSquared(Who->GetActorLocation(), Owner->GetActorLocation()) > FMath::Square(400.f))
	{
		bForcing = false;
		GetWorld()->GetTimerManager().ClearTimer(ForceTimer);
		return;
	}
	if (ForceElapsed >= ForceSeconds)
	{
		bForcing = false;
		GetWorld()->GetTimerManager().ClearTimer(ForceTimer);
		Unlock(Who, AccessControlTags::Access_Method_Force);
	}
}

FText UAccessLockComponent::GetInteractionDisplayName_Implementation() const
{
	if (!bLocked)
	{
		return FText::GetEmpty(); // nothing to do: the owner's own interaction takes over
	}
	const FText Name = GetDisplayLockName();
	if (bForcing)
	{
		return FText::Format(GameText::Get(TEXT("Access.Prompt.Forcing"), LOCTEXT("Forcing", "Forcing {0}...")), Name);
	}

	const AActor* Viewer = GetLocalViewer();
	if (const UItemDefinition* Key = FindKeyFor(Viewer))
	{
		return FText::Format(GameText::Get(TEXT("Access.Prompt.UseKey"), LOCTEXT("UseKey", "Unlock {0} ({1})")), Name, Key->DisplayName);
	}
	if (KnowsCode())
	{
		return CodeDisplay.IsEmpty()
			? FText::Format(GameText::Get(TEXT("Access.Prompt.TypeCode"), LOCTEXT("TypeCode", "Enter the code of {0}")), Name)
			: FText::Format(GameText::Get(TEXT("Access.Prompt.TypeKnownCode"), LOCTEXT("TypeCodeValue", "Enter code {1} ({0})")), Name, CodeDisplay);
	}
	if (const UItemDefinition* Tool = FindForceToolFor(Viewer))
	{
		return FText::Format(GameText::Get(TEXT("Access.Prompt.Force"), LOCTEXT("Force", "Force {0} with {1} (noisy)")), Name, Tool->DisplayName);
	}
	return LockedHint.IsEmpty()
		? FText::Format(GameText::Get(TEXT("Access.Prompt.Locked"), LOCTEXT("Locked", "{0}: locked")), Name)
		: FText::Format(GameText::Get(TEXT("Access.Prompt.LockedHint"), LOCTEXT("LockedHint", "{0}: {1}")), Name, LockedHint);
}

FText UAccessLockComponent::GetDisplayLockName() const
{
	return LockName.IsEmpty() ? GameText::Get(TEXT("Access.DefaultLockName"), LOCTEXT("DefaultLockName", "Lock")) : LockName;
}

const AActor* UAccessLockComponent::GetLocalViewer() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	return PC ? PC->GetPawn() : nullptr;
}

// --- Lock state -------------------------------------------------------------------------------

void UAccessLockComponent::Unlock(AActor* ByWho, FGameplayTag Method)
{
	if (!bLocked)
	{
		return;
	}
	bLocked = false;
	if (!bRelockable)
	{
		if (UAccessSubsystem* Access = GetAccessSubsystem())
		{
			Access->MarkUnlocked(GetPersistentId());
		}
	}
	ApplyToOwner(ByWho);
	if (UnlockSound && GetOwner())
	{
		UGameplayStatics::PlaySoundAtLocation(this, UnlockSound, GetOwner()->GetActorLocation());
	}
	OnLockChanged.Broadcast(false, ByWho);
	Publish(AccessControlTags::Event_Access_Unlocked, ByWho, Method);
}

void UAccessLockComponent::Lock()
{
	if (bLocked)
	{
		return;
	}
	bLocked = true;
	if (UAccessSubsystem* Access = GetAccessSubsystem())
	{
		Access->MarkLocked(GetPersistentId());
	}
	ApplyToOwner(nullptr);
	OnLockChanged.Broadcast(true, nullptr);
}

void UAccessLockComponent::Publish(const FGameplayTag& EventTag, AActor* ByWho, const FGameplayTag& Extra)
{
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus || !GetOwner())
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, GetOwner(), ByWho);
	if (Extra.IsValid())
	{
		Context.AdditionalTags.AddTag(Extra);
	}
	Bus->Broadcast(EventTag, Context);
}

#undef LOCTEXT_NAMESPACE
