#include "System/WorldStateSubsystem.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Map/BaseMapGenerator.h"
#include "Map/BaseRoomData.h"
#include "Engine/LevelStreaming.h"
#include "StructUtils/InstancedStruct.h"

void UWorldStateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("WorldState"), this);
	}
}

void UWorldStateSubsystem::CaptureMapFromGenerator(ABaseMapGenerator* Generator)
{
	if (!Generator)
	{
		return;
	}

	SpawnedRooms.Empty();
	for (int32 FloorIndex = 0; FloorIndex < Generator->Floors.Num(); FloorIndex++)
	{
		for (ABaseRoomData* Room : Generator->GetSpawnedRooms(FloorIndex))
		{
			if (!Room || !Room->OwningLevel)
			{
				continue;
			}

			FSavedRoomData RoomData;
			RoomData.RoomAsset = Room->SourceDataAsset;
			RoomData.Transform = Room->OwningLevel->LevelTransform;
			SpawnedRooms.Add(RoomData);
		}
	}
}

FInstancedStruct UWorldStateSubsystem::CaptureState_Implementation() const
{
	FWorldStateSaveData Data;
	Data.Train = Train;
	Data.SpawnedRooms = SpawnedRooms;
	return FInstancedStruct::Make(Data);
}

void UWorldStateSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FWorldStateSaveData* Data = InState.GetPtr<FWorldStateSaveData>())
	{
		Train = Data->Train;
		SpawnedRooms = Data->SpawnedRooms;
	}
}
