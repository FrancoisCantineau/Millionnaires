#include "PlayerRecoverySaveBridge.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Core/PersistentActorComponent.h"
#include "CrewMemberComponent.h"
#include "CrewRelaySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "StructUtils/InstancedStruct.h"
#include "TimerManager.h"

namespace PlayerRecoverySaveBridgePrivate
{
	// Must stay unique project-wide.
	static const FName RecordKey(TEXT("CrewRelay"));

	static UGlobalSaveableRegistrySubsystem* GetRegistry(const UWorld* World)
	{
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UGlobalSaveableRegistrySubsystem>() : nullptr;
	}
}

bool UPlayerRecoverySaveBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPlayerRecoverySaveBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(&InWorld))
	{
		BodyHandle = Relay->OnBodyAdded.AddUObject(this, &UPlayerRecoverySaveBridge::HandleBodyAdded);
	}
	TearDownHandle = FWorldDelegates::OnWorldBeginTearDown.AddUObject(this, &UPlayerRecoverySaveBridge::HandleWorldTearDown);

	// Registering applies what the last level or a loaded save left: wait for the player to be there.
	InWorld.GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (UGlobalSaveableRegistrySubsystem* Registry = PlayerRecoverySaveBridgePrivate::GetRegistry(GetWorld()))
		{
			Registry->RegisterGlobalSaveable(PlayerRecoverySaveBridgePrivate::RecordKey, this);
		}
	}));
}

void UPlayerRecoverySaveBridge::HandleWorldTearDown(UWorld* World)
{
	UGlobalSaveableRegistrySubsystem* Registry = PlayerRecoverySaveBridgePrivate::GetRegistry(World);
	if (World != GetWorld() || !Registry)
	{
		return;
	}
	const TWeakObjectPtr<UObject>* Current = Registry->GetRegistered().Find(PlayerRecoverySaveBridgePrivate::RecordKey);
	if (Current && Current->Get() == this)
	{
		// The bodies wait in this level until the player comes back.
		Registry->SetPendingState(PlayerRecoverySaveBridgePrivate::RecordKey, CaptureState_Implementation());
		Registry->UnregisterGlobalSaveable(PlayerRecoverySaveBridgePrivate::RecordKey);
	}
}

void UPlayerRecoverySaveBridge::Deinitialize()
{
	FWorldDelegates::OnWorldBeginTearDown.Remove(TearDownHandle);
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(GetWorld()))
	{
		Relay->OnBodyAdded.Remove(BodyHandle);
	}
	Super::Deinitialize();
}

void UPlayerRecoverySaveBridge::HandleBodyAdded(AActor* Body, bool bRestored)
{
	const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body);
	if (!Crew || Crew->CrewId.IsNone())
	{
		return;
	}
	const FName Key(*FString::Printf(TEXT("Crew.%s"), *Crew->CrewId.ToString()));

	UPersistentActorComponent* Persistent = Body->FindComponentByClass<UPersistentActorComponent>();
	const bool bAdded = Persistent == nullptr;
	if (bAdded)
	{
		Persistent = NewObject<UPersistentActorComponent>(Body, TEXT("PersistentBody"));
	}
	Persistent->bSaveTransform = false; // the "CrewRelay" record knows where the body lies
	if (!bRestored)
	{
		// Pockets of an earlier fall, long since emptied.
		if (UGlobalSaveableRegistrySubsystem* Registry = PlayerRecoverySaveBridgePrivate::GetRegistry(GetWorld()))
		{
			Registry->RemovePendingState(FName(*FString::Printf(TEXT("Actor.%s"), *Key.ToString())));
		}
	}
	Persistent->SetPersistentKey(Key);
	if (bAdded)
	{
		Persistent->RegisterComponent();
	}
}

FInstancedStruct UPlayerRecoverySaveBridge::CaptureState_Implementation() const
{
	const UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(this);
	return Relay ? FInstancedStruct::Make(Relay->GetSaveData()) : FInstancedStruct();
}

void UPlayerRecoverySaveBridge::RestoreState_Implementation(const FInstancedStruct& InState)
{
	UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(this);
	const FCrewRelaySaveData* Data = InState.GetPtr<FCrewRelaySaveData>();
	if (Relay && Data)
	{
		Relay->RestoreSaveData(*Data);
	}
}
