#pragma once

#include "CoreMinimal.h"
#include "Runtime/WorldActorsSaveSubsystem.h"
#include "CreatureSaveSubsystem.generated.h"

USTRUCT()
struct CREATURESAVEBRIDGE_API FCreatureSaveData
{
	GENERATED_BODY()

	/** 0..1. Negative: this creature has no health. */
	UPROPERTY()
	float Health01 = -1.f;
};

/**
 * Saves the pawns placed in the levels with a Creature component (record "Creatures"): dead ones are
 * gone, the others are where they were with the health they had left. Their mood is not saved: they
 * look for the player again.
 */
UCLASS()
class CREATURESAVEBRIDGE_API UCreatureSaveSubsystem : public UWorldActorsSaveSubsystem
{
	GENERATED_BODY()

public:
	UCreatureSaveSubsystem();

protected:
	virtual bool IsTracked(const AActor& Actor) const override;
	virtual bool IsGone(const AActor& Actor) const override;
	virtual FInstancedStruct CaptureActor(const AActor& Actor) const override;
	virtual void RestoreActor(AActor& Actor, const FInstancedStruct& State) override;
};
