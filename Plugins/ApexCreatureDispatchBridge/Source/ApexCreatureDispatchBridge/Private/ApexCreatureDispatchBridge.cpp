#include "ApexCreatureDispatchBridge.h"

#include "ApexCreatureSubsystem.h"
#include "ApexCreatureTags.h"
#include "Core/GameplayEventContext.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "Event/GameplayEventBus.h"
#include "Text/GameTextSettings.h"

#include "Engine/GameInstance.h"

#define LOCTEXT_NAMESPACE "ApexCreatureDispatchBridge"

namespace ApexCreatureDispatchBridgePrivate
{
	bool IsTeamOut(EDispatchMissionState State)
	{
		return State == EDispatchMissionState::Accepted || State == EDispatchMissionState::Traveling
			|| State == EDispatchMissionState::Working || State == EDispatchMissionState::Returning;
	}
}

void UApexCreatureDispatchBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UApexCreatureSubsystem* Subsystem = Collection.InitializeDependency<UApexCreatureSubsystem>();
	Dispatch = Collection.InitializeDependency<UDispatchSubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);
	Apex = Subsystem;
	if (Subsystem)
	{
		MovedHandle = Subsystem->OnMovedNative.AddUObject(this, &UApexCreatureDispatchBridge::HandleMoved);
	}
	if (Bus)
	{
		// The bus and not the phases: a restored save must not announce the visit again.
		const TArray<FGameplayTag> Tags = { ApexCreatureTags::Event_Apex_Stirring, ApexCreatureTags::Event_Apex_Left };
		for (const FGameplayTag& Tag : Tags)
		{
			BusHandles.Emplace(Tag, Bus->SubscribeNative(Tag, this, [this](const FEventContext& Context) { HandleEvent(Context); }));
		}
	}
}

void UApexCreatureDispatchBridge::Deinitialize()
{
	if (UApexCreatureSubsystem* Subsystem = Apex.Get())
	{
		Subsystem->OnMovedNative.Remove(MovedHandle);
	}
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Entry : BusHandles)
		{
			Bus->Unsubscribe(Entry.Key, Entry.Value);
		}
	}
	BusHandles.Reset();
	Apex.Reset();
	Dispatch.Reset();
	Super::Deinitialize();
}

void UApexCreatureDispatchBridge::HandleEvent(const FEventContext& Context)
{
	const UApexCreatureSubsystem* Subsystem = Apex.Get();
	if (!Subsystem)
	{
		return;
	}
	const FGameplayTag Zone = Subsystem->GetZone(); // still set when it leaves
	if (Context.EventTag == ApexCreatureTags::Event_Apex_Stirring)
	{
		LogZone(TEXT("ApexCreatureDispatch.Log.Stirring"), LOCTEXT("Log.Stirring", "Unexplained power surge: {Zone}."), Zone);
		HitTeamsOut(Zone);
	}
	else
	{
		LogZone(TEXT("ApexCreatureDispatch.Log.Left"), LOCTEXT("Log.Left", "Ship voltage back to normal. Last surge: {Zone}."), Zone);
	}
}

void UApexCreatureDispatchBridge::HandleMoved(const FGameplayTag& From, const FGameplayTag& To, FName LinkSource)
{
	if (bLogMoves)
	{
		LogZone(TEXT("ApexCreatureDispatch.Log.Moved"), LOCTEXT("Log.Moved", "The surge is moving: {Zone}."), To);
	}
	HitTeamsOut(To);
}

void UApexCreatureDispatchBridge::HitTeamsOut(const FGameplayTag& Zone)
{
	const UApexCreatureSubsystem* Subsystem = Apex.Get();
	UDispatchSubsystem* DispatchSubsystem = Dispatch.Get();
	if (!Subsystem || !DispatchSubsystem || !Zone.IsValid())
	{
		return;
	}
	TArray<FText> Lines = GameText::GetAll(TEXT("ApexCreatureDispatch.Radio."));
	if (Lines.Num() == 0)
	{
		Lines.Add(LOCTEXT("Radio", "{Agent} here... every lamp in {Zone} just got brighter. We're switching ours off."));
	}
	for (const FDispatchActiveMission& Mission : DispatchSubsystem->GetActiveMissions())
	{
		if (!ApexCreatureDispatchBridgePrivate::IsTeamOut(Mission.state) || !UApexCreatureSubsystem::ZonesOverlap(Mission.target.Zone, Zone))
		{
			continue;
		}
		DispatchSubsystem->AddMissionSuccessModifier(Mission.missionId, -SuccessPenalty);
		for (const FName& AgentId : Mission.activeAgentIds)
		{
			DispatchSubsystem->AddAgentStress(AgentId, Stress);
		}
		if (Mission.activeAgentIds.Num() == 0)
		{
			continue;
		}
		const FName Speaker = Mission.activeAgentIds[FMath::RandHelper(Mission.activeAgentIds.Num())];
		FFormatNamedArguments Args;
		Args.Add(TEXT("Agent"), DispatchSubsystem->GetAgentDisplayName(Speaker));
		Args.Add(TEXT("Zone"), Mission.target.ZoneName.IsEmpty() ? Subsystem->GetZoneDisplayName(Zone) : Mission.target.ZoneName);
		DispatchSubsystem->AddLog(Mission.missionId, Speaker, FText::Format(Lines[FMath::RandHelper(Lines.Num())], Args), DispatchTags::Log_Radio);
	}
}

void UApexCreatureDispatchBridge::LogZone(const TCHAR* Key, const FText& Default, const FGameplayTag& Zone)
{
	const UApexCreatureSubsystem* Subsystem = Apex.Get();
	UDispatchSubsystem* DispatchSubsystem = Dispatch.Get();
	if (!Subsystem || !DispatchSubsystem || !Zone.IsValid())
	{
		return;
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Zone"), Subsystem->GetZoneDisplayName(Zone));
	DispatchSubsystem->AddLog(FGuid(), NAME_None, FText::Format(GameText::Get(FName(Key), Default), Args), DispatchTags::Log_Alert);
}

#undef LOCTEXT_NAMESPACE
