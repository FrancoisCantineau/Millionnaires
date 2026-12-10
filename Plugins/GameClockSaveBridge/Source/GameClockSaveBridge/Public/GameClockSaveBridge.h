#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "GameClockSaveBridge.generated.h"

/**
 * Saves the game clock (UGameClockSubsystem, GameplayCore) with SaveFramework, as the global record
 * "GameClock". Disable this plugin and the clock simply restarts at each launch.
 */
UCLASS()
class GAMECLOCKSAVEBRIDGE_API UGameClockSaveBridge : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;
};
