#pragma once

#include "CoreMinimal.h"
#include "Runtime/WorldActorsSaveSubsystem.h"
#include "UObject/SoftObjectPtr.h"
#include "ItemSaveSubsystem.generated.h"

class UItemDefinition;

USTRUCT()
struct ITEMSAVEBRIDGE_API FItemActorSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TSoftObjectPtr<UItemDefinition> Item;

	UPROPERTY()
	int32 Amount = 1;
};

/**
 * Saves every AItemActor lying in the levels (record "WorldItems"): picked up = gone for good,
 * half-taken = what is left, dropped during the game = recreated where it was.
 */
UCLASS()
class ITEMSAVEBRIDGE_API UItemSaveSubsystem : public UWorldActorsSaveSubsystem
{
	GENERATED_BODY()

public:
	UItemSaveSubsystem();

protected:
	virtual FInstancedStruct CaptureActor(const AActor& Actor) const override;
	virtual void RestoreActor(AActor& Actor, const FInstancedStruct& State) override;
};
