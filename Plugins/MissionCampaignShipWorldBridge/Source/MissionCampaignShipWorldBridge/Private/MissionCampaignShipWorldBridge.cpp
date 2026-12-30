#include "MissionCampaignShipWorldBridge.h"

#include "Engine/World.h"
#include "Map/Events/IncidentDirector.h"

bool UMissionCampaignShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UMissionCampaignShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UMissionCampaignSubsystem* Campaign = InWorld.GetSubsystem<UMissionCampaignSubsystem>())
	{
		Campaign->OnNodeChanged.AddDynamic(this, &UMissionCampaignShipWorldBridge::HandleNodeChanged);
		HandleNodeChanged(NAME_None, ECampaignNodeState::Locked); // a save may have been loaded first
	}
}

void UMissionCampaignShipWorldBridge::Deinitialize()
{
	if (UMissionCampaignSubsystem* Campaign = UMissionCampaignSubsystem::Get(GetWorld()))
	{
		Campaign->OnNodeChanged.RemoveDynamic(this, &UMissionCampaignShipWorldBridge::HandleNodeChanged);
	}
	Super::Deinitialize();
}

void UMissionCampaignShipWorldBridge::HandleNodeChanged(FName /*NodeId*/, ECampaignNodeState /*NewState*/)
{
	const UMissionCampaignSubsystem* Campaign = UMissionCampaignSubsystem::Get(GetWorld());
	UIncidentDirector* Director = GetWorld() ? GetWorld()->GetSubsystem<UIncidentDirector>() : nullptr;
	const int32 HoldAt = GetDefault<UMissionCampaignIncidentSettings>()->HoldRandomIncidentsAt;
	if (Campaign && Director)
	{
		Director->SetPaused(TEXT("MissionCampaign"), HoldAt > 0 && Campaign->GetOpenCount() >= HoldAt);
	}
}
