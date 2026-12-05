#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "OrchestratorSaveBridge.generated.h"

/**
 * BRIDGE GameplayOrchestrator <-> SaveFramework.
 * The orchestrator's UGameplayWorldStateSubsystem already knows how to capture/restore itself
 * (ISaveableSubsystem) but never writes to disk; SaveFramework writes to disk but knows nothing
 * about the orchestrator. This bridge registers the global record "OrchestratorWorldState"
 * and forwards to the orchestrator, so neither plugin depends on the other.
 */
UCLASS()
class ORCHESTRATORSAVEBRIDGE_API UOrchestratorSaveBridge : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;
};
