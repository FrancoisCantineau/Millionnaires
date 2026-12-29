#include "MissionCampaignSave.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "MissionCampaignSubsystem.h"
#include "StructUtils/InstancedStruct.h"

void UMissionCampaignSave::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);
	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("MissionCampaign"), this);
	}
}

FInstancedStruct UMissionCampaignSave::CaptureState_Implementation() const
{
	const UMissionCampaignSubsystem* Campaign = UMissionCampaignSubsystem::Get(GetGameInstance());
	return Campaign ? FInstancedStruct::Make(Campaign->GetSaveData()) : FInstancedStruct();
}

void UMissionCampaignSave::RestoreState_Implementation(const FInstancedStruct& InState)
{
	UMissionCampaignSubsystem* Campaign = UMissionCampaignSubsystem::Get(GetGameInstance());
	const FMissionCampaignSaveData* Data = InState.GetPtr<FMissionCampaignSaveData>();
	if (Campaign && Data)
	{
		Campaign->RestoreSaveData(*Data);
	}
}
