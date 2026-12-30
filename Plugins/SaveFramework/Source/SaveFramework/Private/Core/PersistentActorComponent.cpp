#include "Core/PersistentActorComponent.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "SaveFrameworkLog.h"

namespace
{
	UGlobalSaveableRegistrySubsystem* GetGlobalRegistry(const UActorComponent* Component)
	{
		const UWorld* World = Component ? Component->GetWorld() : nullptr;
		UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UGlobalSaveableRegistrySubsystem>() : nullptr;
	}
}

const FName UPersistentActorComponent::MovingFloorTag(TEXT("MovingFloor"));

FOnPersistentActorBeginPlay& UPersistentActorComponent::OnActorBeginPlay()
{
	static FOnPersistentActorBeginPlay Delegate;
	return Delegate;
}

UActorComponent* UPersistentActorComponent::FindOrAddComponent(TSubclassOf<UActorComponent> ComponentClass, FName ComponentName)
{
	AActor* Owner = GetOwner();
	if (!Owner || !ComponentClass)
	{
		return nullptr;
	}
	if (UActorComponent* Existing = Owner->FindComponentByClass(ComponentClass))
	{
		return Existing;
	}
	UActorComponent* Added = NewObject<UActorComponent>(Owner, ComponentClass, ComponentName);
	Owner->AddInstanceComponent(Added);
	Added->RegisterComponent();
	return Added;
}

UPersistentActorComponent::UPersistentActorComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FName UPersistentActorComponent::GetGlobalKey() const
{
	return FName(*FString::Printf(TEXT("Actor.%s"), *PersistentKey.ToString()));
}

void UPersistentActorComponent::BeginPlay()
{
	Super::BeginPlay();

	if (PersistentKey.IsNone())
	{
		UE_LOG(LogSaveFramework, Warning, TEXT("SaveFramework: %s has a Persistent Actor component without key, not saved."), *GetNameSafe(GetOwner()));
		return;
	}
	OnActorBeginPlay().Broadcast(*this);

	// Registering applies any state waiting for this key (loaded save or level travel). Wait one
	// tick so that every other component of the owner has run its BeginPlay (which would otherwise
	// reset the values we restore).
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (UGlobalSaveableRegistrySubsystem* Registry = GetGlobalRegistry(this))
			{
				Registry->RegisterGlobalSaveable(GetGlobalKey(), this);
			}
		}));
		if (bSaveTransform && bSaveLastFirmGround && GetOwner() && GetOwner()->IsA<ACharacter>())
		{
			World->GetTimerManager().SetTimer(FirmGroundTimer, this, &UPersistentActorComponent::RememberFirmGround, 0.5f, true);
		}
	}
}

bool UPersistentActorComponent::IsOnFirmGround() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character || Character->IsCrouched())
	{
		return false;
	}
	const UPrimitiveComponent* Floor = Character->GetMovementBase();
	const AActor* FloorActor = Floor ? Floor->GetOwner() : nullptr;
	if (!Floor || Floor->IsSimulatingPhysics())
	{
		return false;
	}
	// The floor may be a door sill or a crate attached to the cabin.
	for (; FloorActor; FloorActor = FloorActor->GetAttachParentActor())
	{
		if (FloorActor->ActorHasTag(MovingFloorTag))
		{
			return false;
		}
	}
	return true;
}

void UPersistentActorComponent::RememberFirmGround()
{
	if (IsOnFirmGround())
	{
		LastFirmGround = GetOwner()->GetActorTransform();
		bHasFirmGround = true;
	}
}

bool UPersistentActorComponent::GetFirmGround(FTransform& OutTransform) const
{
	// Only for whoever is being played: a body lying in an elevator is where it is.
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!bSaveLastFirmGround || !bHasFirmGround || !Pawn || !Pawn->IsPlayerControlled() || IsOnFirmGround())
	{
		return false;
	}
	OutTransform = LastFirmGround;
	return true;
}

bool UPersistentActorComponent::IsRegisteredInSave() const
{
	const UGlobalSaveableRegistrySubsystem* Registry = GetGlobalRegistry(this);
	const TWeakObjectPtr<UObject>* Current = Registry ? Registry->GetRegistered().Find(GetGlobalKey()) : nullptr;
	return Current && Current->Get() == this;
}

void UPersistentActorComponent::SetPersistentKey(FName NewKey)
{
	if (NewKey.IsNone() || NewKey == PersistentKey)
	{
		return;
	}
	// Not registered yet (just spawned): BeginPlay will do it with the new key.
	const bool bWasRegistered = IsRegisteredInSave();
	UGlobalSaveableRegistrySubsystem* Registry = GetGlobalRegistry(this);
	if (bWasRegistered)
	{
		Registry->UnregisterGlobalSaveable(GetGlobalKey());
	}
	PersistentKey = NewKey;
	if (bWasRegistered)
	{
		Registry->RegisterGlobalSaveable(GetGlobalKey(), this);
	}
}

void UPersistentActorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FirmGroundTimer);
	}
	if (UGlobalSaveableRegistrySubsystem* Registry = GetGlobalRegistry(this))
	{
		const FName Key = GetGlobalKey();
		const TWeakObjectPtr<UObject>* Current = Registry->GetRegistered().Find(Key);
		if (Current && Current->Get() == this)
		{
			if (bCarryOverLevelTravel && EndPlayReason == EEndPlayReason::LevelTransition)
			{
				Registry->SetPendingState(Key, CaptureState_Implementation());
			}
			Registry->UnregisterGlobalSaveable(Key);
		}
	}
	Super::EndPlay(EndPlayReason);
}

FInstancedStruct UPersistentActorComponent::CaptureState_Implementation() const
{
	FPersistentActorSaveData Data;
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return FInstancedStruct::Make(Data);
	}

	if (bSaveTransform)
	{
		Data.bHasTransform = true;
		if (!GetFirmGround(Data.Transform))
		{
			Data.Transform = Owner->GetActorTransform();
		}
		if (const APawn* Pawn = Cast<APawn>(Owner))
		{
			Data.ControlRotation = Pawn->GetControlRotation();
		}
	}

	if (Owner->Implements<USaveable>())
	{
		Data.ActorState = ISaveable::Execute_CaptureState(const_cast<AActor*>(Owner));
	}

	TInlineComponentArray<UActorComponent*> Components(Owner);
	for (UActorComponent* Component : Components)
	{
		if (!Component || Component == this || !Component->Implements<USaveable>() || ExcludedComponents.Contains(Component->GetFName()))
		{
			continue;
		}
		Data.Components.Add(Component->GetFName(), ISaveable::Execute_CaptureState(Component));
	}
	return FInstancedStruct::Make(Data);
}

void UPersistentActorComponent::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FPersistentActorSaveData* Data = InState.GetPtr<FPersistentActorSaveData>();
	AActor* Owner = GetOwner();
	if (!Data || !Owner)
	{
		return;
	}

	if (bSaveTransform && Data->bHasTransform)
	{
		Owner->SetActorTransform(Data->Transform, false, nullptr, ETeleportType::TeleportPhysics);
		// The place it was standing on before the load is not a place of this game.
		LastFirmGround = Data->Transform;
		if (APawn* Pawn = Cast<APawn>(Owner))
		{
			if (AController* Controller = Pawn->GetController())
			{
				Controller->SetControlRotation(Data->ControlRotation);
			}
		}
	}

	if (Owner->Implements<USaveable>() && Data->ActorState.IsValid())
	{
		ISaveable::Execute_RestoreState(Owner, Data->ActorState);
	}

	TInlineComponentArray<UActorComponent*> Components(Owner);
	for (UActorComponent* Component : Components)
	{
		if (!Component || Component == this || !Component->Implements<USaveable>() || ExcludedComponents.Contains(Component->GetFName()))
		{
			continue;
		}
		if (const FInstancedStruct* ComponentState = Data->Components.Find(Component->GetFName()))
		{
			ISaveable::Execute_RestoreState(Component, *ComponentState);
		}
	}
}
