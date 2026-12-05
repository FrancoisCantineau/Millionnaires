#pragma once

#include "CoreMinimal.h"
#include "WorldData.generated.h"


class URoomDataAsset;

USTRUCT(BlueprintType)
struct FTrainState
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite)
    float Distance = 0.f;

    UPROPERTY(BlueprintReadWrite)
    bool bIsMoving = false;

    UPROPERTY(BlueprintReadWrite)
    int32 CurrentLine = 0;
    
    UPROPERTY(BlueprintReadWrite)
    int32 CurrentStop = 0;
    
};

USTRUCT(BlueprintType)
struct FSavedRoomData
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite)
    FTransform Transform;

    UPROPERTY(BlueprintReadWrite)
    URoomDataAsset* RoomAsset = nullptr;
};

/** What UWorldStateSubsystem writes into the SaveFramework save (global record "WorldState"). */
USTRUCT()
struct FWorldStateSaveData
{
    GENERATED_BODY()

    UPROPERTY()
    FTrainState Train;

    UPROPERTY()
    TArray<FSavedRoomData> SpawnedRooms;
};
