#include "MissionSaveBridge.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "MissionRunSubsystem.h"
#include "StructUtils/InstancedStruct.h"

namespace MissionSaveBridgePrivate
{
	static UMissionRunSubsystem* GetMissions(const UGameInstanceSubsystem& Subsystem)
	{
		const UGameInstance* GameInstance = Subsystem.GetGameInstance();
		const UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
		return World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	}
}

void UMissionSaveBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("Missions"), this);
	}
}

FInstancedStruct UMissionSaveBridge::CaptureState_Implementation() const
{
	const UMissionRunSubsystem* Missions = MissionSaveBridgePrivate::GetMissions(*this);
	return Missions ? FInstancedStruct::Make(Missions->GetSaveData()) : FInstancedStruct();
}

void UMissionSaveBridge::RestoreState_Implementation(const FInstancedStruct& InState)
{
	UMissionRunSubsystem* Missions = MissionSaveBridgePrivate::GetMissions(*this);
	const FMissionRunSaveData* Data = InState.GetPtr<FMissionRunSaveData>();
	if (Missions && Data)
	{
		Missions->RestoreSaveData(*Data);
	}
}
