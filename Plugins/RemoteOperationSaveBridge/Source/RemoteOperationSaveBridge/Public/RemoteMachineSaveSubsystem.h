#pragma once

#include "CoreMinimal.h"
#include "Runtime/WorldActorsSaveSubsystem.h"
#include "RemoteMachineSaveSubsystem.generated.h"

/** Saves every placed pawn with a Remote Operable component (record "RemoteMachines"). */
UCLASS()
class REMOTEOPERATIONSAVEBRIDGE_API URemoteMachineSaveSubsystem : public UWorldActorsSaveSubsystem
{
	GENERATED_BODY()

public:
	URemoteMachineSaveSubsystem();

protected:
	virtual bool IsTracked(const AActor& Actor) const override;
	virtual FInstancedStruct CaptureActor(const AActor& Actor) const override;
	virtual void RestoreActor(AActor& Actor, const FInstancedStruct& State) override;
};
