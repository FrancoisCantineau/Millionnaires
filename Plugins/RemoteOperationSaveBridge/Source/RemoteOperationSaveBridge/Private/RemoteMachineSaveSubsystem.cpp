#include "RemoteMachineSaveSubsystem.h"

#include "GameFramework/Pawn.h"
#include "RemoteOperableComponent.h"

URemoteMachineSaveSubsystem::URemoteMachineSaveSubsystem()
{
	RecordKey = TEXT("RemoteMachines");
	TrackedClass = APawn::StaticClass();
	bSavePlacedTransform = true;
}

bool URemoteMachineSaveSubsystem::IsTracked(const AActor& Actor) const
{
	return Actor.FindComponentByClass<URemoteOperableComponent>() != nullptr;
}

FInstancedStruct URemoteMachineSaveSubsystem::CaptureActor(const AActor& Actor) const
{
	const URemoteOperableComponent* Machine = Actor.FindComponentByClass<URemoteOperableComponent>();
	return Machine ? FInstancedStruct::Make(Machine->GetSaveData()) : FInstancedStruct();
}

void URemoteMachineSaveSubsystem::RestoreActor(AActor& Actor, const FInstancedStruct& State)
{
	URemoteOperableComponent* Machine = Actor.FindComponentByClass<URemoteOperableComponent>();
	const FRemoteMachineSaveData* Data = State.GetPtr<FRemoteMachineSaveData>();
	if (Machine && Data)
	{
		Machine->RestoreSaveData(*Data);
	}
}
