#pragma once

#include "CoreMinimal.h"
#include "Runtime/WorldActorsSaveSubsystem.h"
#include "ThrowableProp.h"
#include "ThrowableSaveSubsystem.generated.h"

USTRUCT()
struct STEALTH_API FThrowableSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	FThrowableKind Kind;
};

/** Things to throw lying in the levels: taken = gone, thrown = lying where it landed. */
UCLASS()
class STEALTH_API UThrowableSaveSubsystem : public UWorldActorsSaveSubsystem
{
	GENERATED_BODY()

public:
	UThrowableSaveSubsystem();

protected:
	virtual FInstancedStruct CaptureActor(const AActor& Actor) const override;
	virtual void RestoreActor(AActor& Actor, const FInstancedStruct& State) override;
};
