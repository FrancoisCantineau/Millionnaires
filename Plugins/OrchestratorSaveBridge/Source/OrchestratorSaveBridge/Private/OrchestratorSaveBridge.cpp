#include "OrchestratorSaveBridge.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "State/GameplayWorldStateSubsystem.h"
#include "Event/GameplayEventSubsystem.h"
#include "StructUtils/InstancedStruct.h"
#include "Engine/GameInstance.h"

void UOrchestratorSaveBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Collection.InitializeDependency<UGameplayWorldStateSubsystem>();
	Collection.InitializeDependency<UGameplayEventSubsystem>();
	Super::Initialize(Collection);

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("OrchestratorWorldState"), this);
	}
}

FInstancedStruct UOrchestratorSaveBridge::CaptureState_Implementation() const
{
	FOrchestratorSaveData Data;
	if (const UGameplayWorldStateSubsystem* WorldState = GetGameInstance()->GetSubsystem<UGameplayWorldStateSubsystem>())
	{
		Data.WorldState = WorldState->CaptureState();
	}
	if (const UGameplayEventSubsystem* Events = GetGameInstance()->GetSubsystem<UGameplayEventSubsystem>())
	{
		Data.FiredOneShots = Events->GetFiredOneShotKeys();
	}
	return FInstancedStruct::Make(Data);
}

void UOrchestratorSaveBridge::RestoreState_Implementation(const FInstancedStruct& InState)
{
	UGameplayWorldStateSubsystem* WorldState = GetGameInstance()->GetSubsystem<UGameplayWorldStateSubsystem>();

	if (const FOrchestratorSaveData* Data = InState.GetPtr<FOrchestratorSaveData>())
	{
		if (WorldState)
		{
			WorldState->RestoreState(Data->WorldState);
		}
		if (UGameplayEventSubsystem* Events = GetGameInstance()->GetSubsystem<UGameplayEventSubsystem>())
		{
			Events->RestoreFiredOneShotKeys(Data->FiredOneShots);
		}
	}
	else if (WorldState)
	{
		// Older saves stored the world state directly.
		WorldState->RestoreState(InState);
	}
}
