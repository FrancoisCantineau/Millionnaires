#include "UpgradeReceiverComponent.h"

#include "Engine/World.h"
#include "TimerManager.h"
#include "UpgradeSubsystem.h"

UUpgradeReceiverComponent::UUpgradeReceiverComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UUpgradeReceiverComponent::BeginPlay()
{
	Super::BeginPlay();
	// Next tick: the gear components (flashlight, weapons manager) have run their own BeginPlay.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UUpgradeReceiverComponent::ApplyDeferred));
	}
}

void UUpgradeReceiverComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UUpgradeSubsystem* Upgrades = UUpgradeSubsystem::Get(this))
	{
		Upgrades->UnregisterReceiver(GetOwner());
	}
	Super::EndPlay(EndPlayReason);
}

void UUpgradeReceiverComponent::ApplyDeferred()
{
	if (UUpgradeSubsystem* Upgrades = UUpgradeSubsystem::Get(this))
	{
		Upgrades->RegisterReceiver(GetOwner());
	}
}

void UUpgradeReceiverComponent::Reapply()
{
	if (UUpgradeSubsystem* Upgrades = UUpgradeSubsystem::Get(this))
	{
		Upgrades->ApplyTo(GetOwner());
	}
}
