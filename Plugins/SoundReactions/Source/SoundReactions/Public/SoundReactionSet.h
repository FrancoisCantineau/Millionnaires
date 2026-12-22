#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SoundReactionTypes.h"
#include "SoundReactionSet.generated.h"

/**
 * The sounds of a game or of a part of it (one set for the ship, one for a DLC...). Sets listed in
 * Project Settings > Sound Reactions are added together.
 */
UCLASS(BlueprintType)
class SOUNDREACTIONS_API USoundReactionSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sounds", meta = (TitleProperty = "Id"))
	TArray<FSoundEventReaction> Events;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sounds", meta = (TitleProperty = "Id"))
	TArray<FSoundActorVoice> Voices;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sounds", meta = (TitleProperty = "Property"))
	TArray<FSoundSlotDefault> SlotDefaults;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sounds", meta = (TitleProperty = "Area"))
	TArray<FSoundArea> Areas;
};
