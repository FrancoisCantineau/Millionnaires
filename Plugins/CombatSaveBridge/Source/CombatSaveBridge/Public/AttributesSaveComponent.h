#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ISaveable.h"
#include "AttributesSaveComponent.generated.h"

USTRUCT()
struct COMBATSAVEBRIDGE_API FAttributesSaveData
{
	GENERATED_BODY()

	/** Base value of each attribute, by name. */
	UPROPERTY()
	TMap<FName, float> Values;
};

/**
 * Saves the attributes of its owner's ability system listed in Project Settings > Combat Save, with
 * the owner's Persistent Actor component. Added by itself to every persistent actor with an ability
 * system. A character saved at 0 health comes back with its starting health: nobody loads a corpse.
 */
UCLASS(ClassGroup = (Save), meta = (BlueprintSpawnableComponent, DisplayName = "Attributes Save"))
class COMBATSAVEBRIDGE_API UAttributesSaveComponent : public UActorComponent, public ISaveable
{
	GENERATED_BODY()

public:
	UAttributesSaveComponent();

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;
};
