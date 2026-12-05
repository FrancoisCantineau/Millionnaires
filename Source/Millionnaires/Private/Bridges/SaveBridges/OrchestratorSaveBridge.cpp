#include "Bridges/SaveBridges/OrchestratorSaveBridge.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "State/GameplayWorldStateSubsystem.h"
#include "StructUtils/InstancedStruct.h"

void UOrchestratorSaveBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Collection.InitializeDependency<UGameplayWorldStateSubsystem>();
	Super::Initialize(Collection);

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("OrchestratorWorldState"), this);
	}
}

FInstancedStruct UOrchestratorSaveBridge::CaptureState_Implementation() const
{
	const UGameplayWorldStateSubsystem* WorldState = GetGameInstance()->GetSubsystem<UGameplayWorldStateSubsystem>();
	return WorldState ? WorldState->CaptureState() : FInstancedStruct();
}

void UOrchestratorSaveBridge::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (UGameplayWorldStateSubsystem* WorldState = GetGameInstance()->GetSubsystem<UGameplayWorldStateSubsystem>())
	{
		WorldState->RestoreState(InState);
	}
}
