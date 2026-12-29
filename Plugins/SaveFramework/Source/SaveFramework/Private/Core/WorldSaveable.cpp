#include "Core/WorldSaveable.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Core/ISaveable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Subsystems/WorldSubsystem.h"
#include "TimerManager.h"

void FWorldSaveable::Start(UWorldSubsystem& InOwner, FName InKey)
{
	Stop();
	Owner = &InOwner;
	Key = InKey;
	UWorld* World = InOwner.GetWorld();
	if (!World || Key.IsNone() || !GetRegistry())
	{
		return;
	}
	TearDownHandle = FWorldDelegates::OnWorldBeginTearDown.AddRaw(this, &FWorldSaveable::HandleWorldTearDown);

	// Every actor has begun play by then: it would reset what the save gives back.
	World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(&InOwner, [this]()
	{
		if (UGlobalSaveableRegistrySubsystem* Registry = GetRegistry())
		{
			Registry->RegisterGlobalSaveable(Key, Owner.Get());
		}
	}));
}

void FWorldSaveable::Stop()
{
	if (TearDownHandle.IsValid())
	{
		FWorldDelegates::OnWorldBeginTearDown.Remove(TearDownHandle);
		TearDownHandle.Reset();
	}
}

UGlobalSaveableRegistrySubsystem* FWorldSaveable::GetRegistry() const
{
	const UWorldSubsystem* Subsystem = Owner.Get();
	const UWorld* World = Subsystem ? Subsystem->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UGlobalSaveableRegistrySubsystem>() : nullptr;
}

void FWorldSaveable::HandleWorldTearDown(UWorld* World)
{
	UWorldSubsystem* Subsystem = Owner.Get();
	UGlobalSaveableRegistrySubsystem* Registry = GetRegistry();
	if (!Subsystem || !Registry || World != Subsystem->GetWorld())
	{
		return;
	}
	const TWeakObjectPtr<UObject>* Current = Registry->GetRegistered().Find(Key);
	if (Current && Current->Get() == Subsystem && Subsystem->Implements<USaveable>())
	{
		Registry->SetPendingState(Key, ISaveable::Execute_CaptureState(Subsystem));
		Registry->UnregisterGlobalSaveable(Key);
	}
}
