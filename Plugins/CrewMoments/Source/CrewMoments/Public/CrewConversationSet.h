#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CrewMomentsTypes.h"
#include "CrewConversationSet.generated.h"

/** Scenes the crew can play during moments. Every asset of this class is found at start (no list to fill). */
UCLASS(BlueprintType)
class CREWMOMENTS_API UCrewConversationSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenes", meta = (TitleProperty = "SceneId"))
	TArray<FCrewScene> Scenes;
};
