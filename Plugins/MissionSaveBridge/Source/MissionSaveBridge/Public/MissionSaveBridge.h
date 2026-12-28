#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "MissionSaveBridge.generated.h"

/**
 * Saves the missions (UMissionRunSubsystem: the dashboard and the running mission) with
 * SaveFramework, as the global record "Missions". Disable this plugin and no mission survives a load.
 */
UCLASS()
class MISSIONSAVEBRIDGE_API UMissionSaveBridge : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;
};
