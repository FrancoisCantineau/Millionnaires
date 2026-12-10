#include "GameClockSaveBridge.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Time/GameClockSubsystem.h"
#include "Engine/GameInstance.h"
#include "StructUtils/InstancedStruct.h"

void UGameClockSaveBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Collection.InitializeDependency<UGameClockSubsystem>();
	Super::Initialize(Collection);

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("GameClock"), this);
	}
}

FInstancedStruct UGameClockSaveBridge::CaptureState_Implementation() const
{
	const UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr;
	return Clock ? FInstancedStruct::Make(Clock->GetSaveData()) : FInstancedStruct();
}

void UGameClockSaveBridge::RestoreState_Implementation(const FInstancedStruct& InState)
{
	UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr;
	if (const FGameClockSaveData* Data = InState.GetPtr<FGameClockSaveData>())
	{
		if (Clock)
		{
			Clock->RestoreSaveData(*Data);
		}
	}
}
