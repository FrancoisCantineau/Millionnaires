// Console commands of the mission campaign:
//   campaign.status                 every node, its state and the time left
//   campaign.start [name or path]   starts a campaign from its beginning (a name: next to the default one)
//   campaign.open <node> / campaign.lose <node> / campaign.stop

#include "MissionCampaignSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "MissionCampaignLog.h"
#include "MissionCampaignSettings.h"

#if !UE_BUILD_SHIPPING

namespace MissionCampaignDebug
{
	static void Print(const FString& Message)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 8.f, FColor::Cyan, Message);
		}
		UE_LOG(LogMissionCampaign, Log, TEXT("[Campaign] %s"), *Message);
	}

	static const TCHAR* StateName(ECampaignNodeState State)
	{
		switch (State)
		{
		case ECampaignNodeState::Locked: return TEXT("locked");
		case ECampaignNodeState::Waiting: return TEXT("waiting");
		case ECampaignNodeState::Open: return TEXT("OPEN");
		default: return TEXT("ended");
		}
	}

	static const TCHAR* OutcomeName(ECampaignOutcome Outcome)
	{
		return Outcome == ECampaignOutcome::Lost ? TEXT(", lost") : (Outcome == ECampaignOutcome::Succeeded ? TEXT(", fixed") : TEXT(""));
	}
}

static FAutoConsoleCommandWithWorldAndArgs GCampaignStatusCmd(
	TEXT("campaign.status"),
	TEXT("campaign.status: the missions of the campaign, their state and the time left."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		const UMissionCampaignSubsystem* Campaign = UMissionCampaignSubsystem::Get(World);
		const UMissionCampaignDefinition* Definition = Campaign ? Campaign->GetCampaign() : nullptr;
		if (!Definition)
		{
			MissionCampaignDebug::Print(TEXT("No campaign."));
			return;
		}
		const UMissionRunSubsystem* Missions = World->GetSubsystem<UMissionRunSubsystem>();
		const TArray<FCampaignNodeStatus> Nodes = Campaign->GetNodes();
		for (int32 Index = 0; Index < Nodes.Num(); ++Index)
		{
			const UMissionDefinition* Mission = Definition->Nodes[Index].Mission.Get();
			const float Left = Campaign->GetTimeLeft(Nodes[Index].Id);
			MissionCampaignDebug::Print(FString::Printf(TEXT("%s: %s%s, opened %d time(s)%s%s%s"), *Nodes[Index].Id.ToString(),
				MissionCampaignDebug::StateName(Nodes[Index].State), MissionCampaignDebug::OutcomeName(Nodes[Index].Outcome), Nodes[Index].TimesOpened,
				Left >= 0.f ? *FString::Printf(TEXT(", %.0f s left"), Left) : TEXT(""),
				Nodes[Index].bWillRelapse ? TEXT(", patched up") : TEXT(""),
				Missions && Mission && Missions->AreObjectivesPlaced(Mission) ? TEXT("") : TEXT(", NOT IN THIS LEVEL")));
		}
		MissionCampaignDebug::Print(FString::Printf(TEXT("%s: %d open, %d lost."), *Definition->GetName(), Campaign->GetOpenCount(), Campaign->GetLosses()));
	}));

static FAutoConsoleCommandWithWorldAndArgs GCampaignStartCmd(
	TEXT("campaign.start"),
	TEXT("campaign.start [name or asset path]: starts a campaign from its beginning."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UMissionCampaignSubsystem* Campaign = UMissionCampaignSubsystem::Get(World);
		const FSoftObjectPath Default = GetDefault<UMissionCampaignSettings>()->DefaultCampaign.ToSoftObjectPath();
		FString Path = Args.Num() > 0 ? Args[0] : Default.ToString();
		if (!Path.Contains(TEXT("/")))
		{
			Path = FPaths::GetPath(Default.ToString()) / Path + TEXT(".") + Path;
		}
		UMissionCampaignDefinition* Definition = LoadObject<UMissionCampaignDefinition>(nullptr, *Path);
		if (!Campaign || !Definition)
		{
			MissionCampaignDebug::Print(TEXT("No such campaign. Usage: campaign.start [DA_Campaign_Test | /Game/Path/DA_Campaign.DA_Campaign]"));
			return;
		}
		Campaign->StartCampaign(Definition);
		MissionCampaignDebug::Print(TEXT("Campaign started."));
	}));

static FAutoConsoleCommandWithWorldAndArgs GCampaignOpenCmd(
	TEXT("campaign.open"),
	TEXT("campaign.open <node>: opens a problem now."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UMissionCampaignSubsystem* Campaign = UMissionCampaignSubsystem::Get(World);
		const bool bDone = Campaign && Args.Num() > 0 && Campaign->OpenNode(FName(*Args[0]));
		MissionCampaignDebug::Print(bDone ? TEXT("Opened.") : TEXT("No such node, or already open (see campaign.status)."));
	}));

static FAutoConsoleCommandWithWorldAndArgs GCampaignLoseCmd(
	TEXT("campaign.lose"),
	TEXT("campaign.lose <node>: too late for this open problem."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UMissionCampaignSubsystem* Campaign = UMissionCampaignSubsystem::Get(World);
		const bool bDone = Campaign && Args.Num() > 0 && Campaign->LoseNode(FName(*Args[0]));
		MissionCampaignDebug::Print(bDone ? TEXT("Lost.") : TEXT("This node is not open (see campaign.status)."));
	}));

static FAutoConsoleCommandWithWorldAndArgs GCampaignStopCmd(
	TEXT("campaign.stop"),
	TEXT("campaign.stop: no more problems from the campaign. Those already there stay."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UMissionCampaignSubsystem* Campaign = UMissionCampaignSubsystem::Get(World))
		{
			Campaign->StopCampaign();
		}
	}));

#endif
