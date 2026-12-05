#include "ShortcutComponent.h"

#include "ShortcutSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

UShortcutComponent::UShortcutComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UShortcutComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UShortcutSubsystem* Shortcuts = GetShortcuts())
	{
		Shortcuts->OnShortcutUnlocked.AddDynamic(this, &UShortcutComponent::HandleShortcutUnlocked);
		Shortcuts->OnShortcutsRestored.AddDynamic(this, &UShortcutComponent::HandleShortcutsRestored);
	}

	// Next tick, so the owner's Blueprint BeginPlay has run before OnOpened(bFromSave) fires.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(this, &UShortcutComponent::HandleShortcutsRestored);
	}
}

void UShortcutComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UShortcutSubsystem* Shortcuts = GetShortcuts())
	{
		Shortcuts->OnShortcutUnlocked.RemoveDynamic(this, &UShortcutComponent::HandleShortcutUnlocked);
		Shortcuts->OnShortcutsRestored.RemoveDynamic(this, &UShortcutComponent::HandleShortcutsRestored);
	}
	Super::EndPlay(EndPlayReason);
}

bool UShortcutComponent::TryUnlock(AActor* Interactor)
{
	if (IsUnlocked())
	{
		return true;
	}

	if (bOneWay && !IsOnUnlockSide(Interactor))
	{
		OnLockedSide.Broadcast(Interactor);
		return false;
	}

	ForceUnlock();
	return true;
}

void UShortcutComponent::ForceUnlock()
{
	UShortcutSubsystem* Shortcuts = GetShortcuts();
	if (Shortcuts && ShortcutTag.IsValid())
	{
		// Broadcasts OnShortcutUnlocked -> HandleShortcutUnlocked opens every actor with this tag.
		Shortcuts->UnlockShortcut(ShortcutTag);
	}
	else
	{
		// No tag: a local, unsaved shortcut.
		ApplyOpenedState(false);
	}
}

bool UShortcutComponent::IsUnlocked() const
{
	if (bOpened)
	{
		return true;
	}
	const UShortcutSubsystem* Shortcuts = GetShortcuts();
	return Shortcuts && Shortcuts->IsShortcutUnlocked(ShortcutTag);
}

bool UShortcutComponent::IsOnUnlockSide(const AActor* Interactor) const
{
	const AActor* Owner = GetOwner();
	if (!Owner || !Interactor)
	{
		return false;
	}
	const FVector ToInteractor = Interactor->GetActorLocation() - Owner->GetActorLocation();
	const float Side = FVector::DotProduct(Owner->GetActorForwardVector(), ToInteractor);
	return bUnlockFromForwardSide ? Side >= 0.f : Side <= 0.f;
}

void UShortcutComponent::HandleShortcutUnlocked(FGameplayTag UnlockedTag)
{
	if (UnlockedTag == ShortcutTag)
	{
		ApplyOpenedState(false);
	}
}

void UShortcutComponent::HandleShortcutsRestored()
{
	const UShortcutSubsystem* Shortcuts = GetShortcuts();
	if (Shortcuts && ShortcutTag.IsValid() && Shortcuts->IsShortcutUnlocked(ShortcutTag))
	{
		ApplyOpenedState(true);
	}
}

void UShortcutComponent::ApplyOpenedState(bool bFromSave)
{
	if (bOpened)
	{
		return;
	}
	bOpened = true;
	OnOpened.Broadcast(bFromSave);
}

UShortcutSubsystem* UShortcutComponent::GetShortcuts() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UShortcutSubsystem>() : nullptr;
}
