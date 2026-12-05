#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "Data/WorldData.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WorldStateSubsystem.generated.h"

class ABaseMapGenerator;

/**
 * Ship / train state that must survive a save: the train and the procedurally spawned rooms.
 * Saved through SaveFramework as the global record "WorldState".
 */
UCLASS()
class MILLIONNAIRES_API UWorldStateSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite)
	FTrainState Train;

	UPROPERTY(BlueprintReadWrite)
	TArray<FSavedRoomData> SpawnedRooms;

	UFUNCTION(BlueprintCallable, Category = "Generator|Rooms")
	void CaptureMapFromGenerator(ABaseMapGenerator* Generator);

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
};
