#pragma once

#include "CoreMinimal.h"
#include "Dispatch/Agents/DispatchGearDefinition.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"

class UDispatchSubsystem;

/** Dispatch data as terminal text, shared by the command handler and the mission sheet. */
namespace TerminalsDispatchText
{
	FText Txt(const TCHAR* Key, const FText& Default);
	FText Percent(float Value01);
	FText Signed(int32 Value);
	FText ResourceName(const FGameplayTag& Resource);
	FText SkillName(EDispatchMissionSkill Skill);
	FText Names(const UDispatchSubsystem& Dispatch, const TArray<FName>& Agents);
	FText OfferName(const FDispatchMissionOffer& Offer);
	FText AgentStatus(EDispatchAgentStatus Status);
	FText MissionStage(EDispatchMissionState State);
	FText Outcome(EDispatchMissionOutcome Value);
	/** Resources of the stockpile, always in the same order. */
	TArray<FGameplayTag> SortedResources(const UDispatchSubsystem& Dispatch);
	FText StoreText(const UDispatchSubsystem& Dispatch, const FGameplayTag& Resource);
	FText ItemName(const UDispatchSubsystem& Dispatch, const TSoftObjectPtr<UObject>& Item);
	/** "4 x RATION". */
	FText HaulLine(const UDispatchSubsystem& Dispatch, const FDispatchHaulEntry& Line);
	/** What a piece of gear does, on one line. */
	FText GearSummary(const FDispatchGearStats& Stats);

	/** Best team available for an offer: adds crew members while they really help. Empty = not enough of them. */
	TArray<FName> PickBestTeam(const UDispatchSubsystem& Dispatch, const FDispatchMissionOffer& Offer, float& OutChance01);
}
