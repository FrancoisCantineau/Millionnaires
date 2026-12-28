#include "TerminalDispatchHandler.h"

#include "Dispatch/Core/DispatchRadioLines.h"
#include "Dispatch/Core/DispatchSettings.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "TerminalsDispatchTags.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "TerminalsDispatch"

namespace TerminalsDispatchPrivate
{
	static FText Txt(const TCHAR* Key, const FText& Default)
	{
		return GameText::Get(FName(Key), Default);
	}

	static FText Percent(float Value01)
	{
		return FText::AsNumber(FMath::RoundToInt(FMath::Clamp(Value01, 0.f, 1.f) * 100.f));
	}

	static FText ResourceName(const FGameplayTag& Resource)
	{
		if (const UDispatchRadioLines* Lines = GetDefault<UDispatchSettings>()->RadioLines.LoadSynchronous())
		{
			return Lines->GetResourceName(Resource);
		}
		FString Name = Resource.ToString();
		int32 Dot = INDEX_NONE;
		if (Name.FindLastChar(TEXT('.'), Dot))
		{
			Name.RightChopInline(Dot + 1);
		}
		return FText::FromString(Name);
	}

	static FText Names(const UDispatchSubsystem& Dispatch, const TArray<FName>& Agents)
	{
		TArray<FText> Parts;
		for (const FName& Id : Agents)
		{
			Parts.Add(Dispatch.GetAgentDisplayName(Id));
		}
		return FText::Join(FText::FromString(TEXT(", ")), Parts);
	}

	static FText OfferName(const FDispatchMissionOffer& Offer)
	{
		return Offer.target.ZoneName.IsEmpty()
			? Offer.definition->title
			: FText::Format(LOCTEXT("OfferName", "{0} - {1}"), Offer.definition->title, Offer.target.ZoneName);
	}

	static FText AgentStatus(EDispatchAgentStatus Status)
	{
		switch (Status)
		{
		case EDispatchAgentStatus::Available: return Txt(TEXT("TerminalsDispatch.Agent.Available"), LOCTEXT("AgentAvailable", "READY"));
		case EDispatchAgentStatus::OnMission: return Txt(TEXT("TerminalsDispatch.Agent.OnMission"), LOCTEXT("AgentOnMission", "OUT"));
		case EDispatchAgentStatus::Recovering: return Txt(TEXT("TerminalsDispatch.Agent.Recovering"), LOCTEXT("AgentRecovering", "IN CARE"));
		case EDispatchAgentStatus::Missing: return Txt(TEXT("TerminalsDispatch.Agent.Missing"), LOCTEXT("AgentMissing", "NO SIGNAL"));
		case EDispatchAgentStatus::Dead: return Txt(TEXT("TerminalsDispatch.Agent.Dead"), LOCTEXT("AgentDead", "DEAD"));
		case EDispatchAgentStatus::Resting: return Txt(TEXT("TerminalsDispatch.Agent.Resting"), LOCTEXT("AgentResting", "ASLEEP"));
		default: return FText::GetEmpty();
		}
	}

	static FText MissionStage(EDispatchMissionState State)
	{
		switch (State)
		{
		case EDispatchMissionState::Accepted:
		case EDispatchMissionState::Traveling: return Txt(TEXT("TerminalsDispatch.Stage.Going"), LOCTEXT("StageGoing", "ON THE WAY"));
		case EDispatchMissionState::Working: return Txt(TEXT("TerminalsDispatch.Stage.Working"), LOCTEXT("StageWorking", "AT WORK"));
		case EDispatchMissionState::Returning: return Txt(TEXT("TerminalsDispatch.Stage.Returning"), LOCTEXT("StageReturning", "COMING BACK"));
		default: return FText::GetEmpty();
		}
	}

	/** Resources of the stockpile, always in the same order. */
	static TArray<FGameplayTag> SortedResources(const UDispatchSubsystem& Dispatch)
	{
		TArray<FGameplayTag> Resources;
		Dispatch.GetStockpile().GetKeys(Resources);
		Resources.Sort([](const FGameplayTag& A, const FGameplayTag& B) { return A.ToString() < B.ToString(); });
		return Resources;
	}

	static FText StoreText(const UDispatchSubsystem& Dispatch, const FGameplayTag& Resource)
	{
		const FText Amount = FText::AsNumber(FMath::RoundToInt(Dispatch.GetStockpileAmount(Resource)));
		const float Days = Dispatch.GetDaysOfSupply(Resource);
		if (Days < 0.f)
		{
			return Amount; // nobody consumes it
		}
		FNumberFormattingOptions Format;
		Format.MaximumFractionalDigits = 1;
		return FText::Format(Txt(TEXT("TerminalsDispatch.Days"), LOCTEXT("Days", "{0} ({1} DAYS)")), Amount, FText::AsNumber(Days, &Format));
	}

	static const TCHAR* AgentSeparator = TEXT("|");
}

using namespace TerminalsDispatchPrivate;

UTerminalDispatchHandler::UTerminalDispatchHandler()
{
	Commands.AddTag(TerminalsDispatchTags::Terminal_Command_Dispatch);
}

UTerminalDispatchHandler::FTeamPick UTerminalDispatchHandler::PickTeam(const UDispatchSubsystem& Dispatch, const FDispatchMissionOffer& Offer) const
{
	const double Time = FPlatformTime::Seconds();
	if (const FTeamPick* Known = Picks.Find(Offer.offerId))
	{
		if (Time - Known->PickedAt < 1.0)
		{
			return *Known;
		}
	}

	FTeamPick Pick;
	Pick.PickedAt = Time;
	const FDispatchMissionSuccessModel& Model = Offer.definition->successModel;
	const int32 MinAgents = FMath::Max(1, Model.minAgents);
	const int32 MaxAgents = FMath::Max(MinAgents, Model.maxAgents);
	TArray<FName> Pool = Dispatch.GetAvailableAgents();
	while (Pool.Num() > 0 && Pick.Agents.Num() < MaxAgents)
	{
		int32 Best = INDEX_NONE;
		float BestChance = -1.f;
		for (int32 Index = 0; Index < Pool.Num(); ++Index)
		{
			TArray<FName> Team = Pick.Agents;
			Team.Add(Pool[Index]);
			float Chance = 0.f;
			FDispatchMissionSuccessBreakdown Breakdown;
			if (Dispatch.ComputeOfferSuccessChance(Offer.offerId, Team, Chance, Breakdown) && Chance > BestChance)
			{
				BestChance = Chance;
				Best = Index;
			}
		}
		// Past the minimum, one more person at risk must be worth it.
		const float MinGain01 = 0.03f;
		if (Best == INDEX_NONE || (Pick.Agents.Num() >= MinAgents && BestChance < Pick.Chance01 + MinGain01))
		{
			break;
		}
		Pick.Agents.Add(Pool[Best]);
		Pick.Chance01 = BestChance;
		Pool.RemoveAt(Best);
	}
	if (Pick.Agents.Num() < MinAgents)
	{
		Pick.Agents.Reset();
		Pick.Chance01 = 0.f;
	}

	// Forget the offers that are gone.
	for (auto It = Picks.CreateIterator(); It; ++It)
	{
		if (Time - It.Value().PickedAt > 10.0)
		{
			It.RemoveCurrent();
		}
	}
	Picks.Add(Offer.offerId, Pick);
	return Pick;
}

void UTerminalDispatchHandler::ListOffers(const UDispatchSubsystem& Dispatch, TArray<FTerminalEntry>& Out) const
{
	for (const FDispatchMissionOffer& Offer : Dispatch.GetOffers())
	{
		// FPS offers are for the player, not for a team sent from here.
		if (!Offer.definition || Offer.missionMode == EDispatchMissionMode::FPS)
		{
			continue;
		}
		const FTeamPick Pick = PickTeam(Dispatch, Offer);
		FTerminalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = OfferName(Offer);
		Entry.Command.Command = TerminalsDispatchTags::Terminal_Command_Dispatch_Send;
		Entry.Command.Link = FName(*Offer.offerId.ToString());
		if (Pick.Agents.Num() > 0)
		{
			// The team named in the question is the one sent, even if the crew changes meanwhile.
			TArray<FString> Ids;
			for (const FName& Id : Pick.Agents)
			{
				Ids.Add(Id.ToString());
			}
			Entry.Command.Function = FName(*FString::Join(Ids, AgentSeparator));
			Entry.Confirm = FText::Format(Txt(TEXT("TerminalsDispatch.Confirm"), LOCTEXT("Confirm", "{0}\n\nTEAM: {1}\nCHANCE: {2} %\n\nSEND THEM?")),
				Offer.definition->description.IsEmpty() ? OfferName(Offer) : Offer.definition->description, Names(Dispatch, Pick.Agents), Percent(Pick.Chance01));
		}
	}
}

void UTerminalDispatchHandler::ListTeams(const UDispatchSubsystem& Dispatch, TArray<FTerminalEntry>& Out) const
{
	for (const FDispatchActiveMission& Mission : Dispatch.GetActiveMissions())
	{
		if (!Mission.definition || Mission.IsFinished())
		{
			continue;
		}
		FTerminalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = FText::Format(LOCTEXT("TeamLine", "{0}: {1}"), Mission.definition->title, Names(Dispatch, Mission.agentIds));
		Entry.Command.Command = TerminalsDispatchTags::Terminal_Command_Dispatch_Recall;
		Entry.Command.Link = FName(*Mission.missionId.ToString());
		Entry.Confirm = FText::Format(Txt(TEXT("TerminalsDispatch.ConfirmRecall"), LOCTEXT("ConfirmRecall", "CALL BACK {0}?")), Names(Dispatch, Mission.agentIds));
	}
}

void UTerminalDispatchHandler::ListResources(const UDispatchSubsystem& Dispatch, TArray<FTerminalEntry>& Out) const
{
	for (const FGameplayTag& Resource : SortedResources(Dispatch))
	{
		FTerminalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = ResourceName(Resource);
		Entry.Command.Command = TerminalsDispatchTags::Terminal_Command_Dispatch_Request;
		Entry.Command.Target = Resource;
	}
}

TArray<FTerminalEntry> UTerminalDispatchHandler::GetListEntries_Implementation(const FTerminalCommandContext& Context) const
{
	TArray<FTerminalEntry> Entries;
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(Context.Terminal);
	if (!Dispatch)
	{
		return Entries;
	}
	const FGameplayTag& Tag = Context.Command.Command;
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Offers))
	{
		ListOffers(*Dispatch, Entries);
	}
	else if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Teams))
	{
		ListTeams(*Dispatch, Entries);
	}
	else if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Request))
	{
		ListResources(*Dispatch, Entries);
	}
	return Entries;
}

FTerminalCommandResult UTerminalDispatchHandler::Send(UDispatchSubsystem& Dispatch, const FTerminalCommand& Command) const
{
	FGuid OfferId;
	FDispatchMissionOffer Offer;
	if (!FGuid::Parse(Command.Link.ToString(), OfferId) || !Dispatch.TryGetOffer(OfferId, Offer) || !Offer.definition)
	{
		return FTerminalCommandResult::Fail(Txt(TEXT("TerminalsDispatch.Gone"), LOCTEXT("Gone", "THIS MISSION IS NO LONGER OFFERED.")));
	}
	TArray<FName> Agents;
	if (!Command.Function.IsNone())
	{
		TArray<FString> Ids;
		Command.Function.ToString().ParseIntoArray(Ids, AgentSeparator, true);
		for (const FString& Id : Ids)
		{
			Agents.Add(FName(*Id));
		}
	}
	else
	{
		Agents = PickTeam(Dispatch, Offer).Agents;
	}
	if (Agents.Num() == 0)
	{
		return FTerminalCommandResult::Fail(Txt(TEXT("TerminalsDispatch.NoTeam"), LOCTEXT("NoTeam", "NOT ENOUGH CREW MEMBERS READY TO GO.")));
	}
	FText Reason;
	if (!Dispatch.CanAcceptOffer(OfferId, Agents, Reason))
	{
		return FTerminalCommandResult::Fail(Reason);
	}
	if (!Dispatch.AcceptOffer(OfferId, Agents).IsValid())
	{
		// Someone refused to go: they say why on the radio.
		return FTerminalCommandResult::Fail(Txt(TEXT("TerminalsDispatch.Refused"), LOCTEXT("Refused", "THE TEAM REFUSES TO GO.")));
	}
	return FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsDispatch.Sent"), LOCTEXT("Sent", "TEAM ON ITS WAY: {0}.")), Names(Dispatch, Agents)));
}

FTerminalCommandResult UTerminalDispatchHandler::ReportCrew(const UDispatchSubsystem& Dispatch) const
{
	FTerminalCommandResult Result;
	for (const FDispatchAgentState& Agent : Dispatch.GetCrew())
	{
		if (Agent.Status == EDispatchAgentStatus::NotRecruited)
		{
			continue;
		}
		Result.Lines.Add(Agent.IsInCrew()
			? FText::Format(Txt(TEXT("TerminalsDispatch.CrewLine"), LOCTEXT("CrewLine", "{0} - {1} - HEALTH {2} % - STRESS {3} %")),
				Dispatch.GetAgentDisplayName(Agent.AgentId), AgentStatus(Agent.Status), Percent(Agent.Health01), Percent(Agent.Stress01))
			: FText::Format(LOCTEXT("CrewLostLine", "{0} - {1}"), Dispatch.GetAgentDisplayName(Agent.AgentId), AgentStatus(Agent.Status)));
	}
	if (Result.Lines.Num() == 0)
	{
		Result.Lines.Add(Txt(TEXT("TerminalsDispatch.NoCrew"), LOCTEXT("NoCrew", "NO CREW MEMBER ON RECORD.")));
	}
	return Result;
}

FTerminalCommandResult UTerminalDispatchHandler::ReportStores(const UDispatchSubsystem& Dispatch) const
{
	FTerminalCommandResult Result;
	for (const FGameplayTag& Resource : SortedResources(Dispatch))
	{
		Result.Lines.Add(FText::Format(LOCTEXT("StoreLine", "{0}: {1}"), ResourceName(Resource), StoreText(Dispatch, Resource)));
	}
	if (Result.Lines.Num() == 0)
	{
		Result.Lines.Add(Txt(TEXT("TerminalsDispatch.NoStores"), LOCTEXT("NoStores", "STORES EMPTY.")));
	}
	return Result;
}

FTerminalCommandResult UTerminalDispatchHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(Context.Terminal);
	if (!Dispatch)
	{
		return FTerminalCommandResult::Fail();
	}
	const FTerminalCommand& Command = Context.Command;
	const FGameplayTag& Tag = Command.Command;

	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Send))
	{
		return Send(*Dispatch, Command);
	}
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Recall))
	{
		FGuid MissionId;
		return FGuid::Parse(Command.Link.ToString(), MissionId) && Dispatch->RecallMission(MissionId)
			? FTerminalCommandResult::Ok(Txt(TEXT("TerminalsDispatch.Recalled"), LOCTEXT("Recalled", "RECALL ORDER SENT.")))
			: FTerminalCommandResult::Fail(Txt(TEXT("TerminalsDispatch.CannotRecall"), LOCTEXT("CannotRecall", "TOO LATE TO CALL THEM BACK.")));
	}
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Crew))
	{
		return ReportCrew(*Dispatch);
	}
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Stores))
	{
		return ReportStores(*Dispatch);
	}
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Request))
	{
		FText Reason;
		const FGuid OfferId = Dispatch->RequestMissionForResource(Command.Target, Reason);
		FDispatchMissionOffer Offer;
		return OfferId.IsValid() && Dispatch->TryGetOffer(OfferId, Offer) && Offer.definition
			? FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsDispatch.Found"), LOCTEXT("Found", "ADDED TO THE BOARD: {0}.")), OfferName(Offer)))
			: FTerminalCommandResult::Fail(Reason);
	}
	return FTerminalCommandResult::Fail();
}

FTerminalCommandStatus UTerminalDispatchHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(Context.Terminal);
	if (!Dispatch)
	{
		return FTerminalCommandStatus();
	}
	const FTerminalCommand& Command = Context.Command;
	const FGameplayTag& Tag = Command.Command;

	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Send))
	{
		FGuid OfferId;
		FDispatchMissionOffer Offer;
		if (!FGuid::Parse(Command.Link.ToString(), OfferId) || !Dispatch->TryGetOffer(OfferId, Offer) || !Offer.definition)
		{
			return FTerminalCommandStatus();
		}
		const FTeamPick Pick = PickTeam(*Dispatch, Offer);
		return Pick.Agents.Num() > 0
			? FTerminalCommandStatus::Make(FText::Format(LOCTEXT("Chance", "{0} %"), Percent(Pick.Chance01)))
			: FTerminalCommandStatus::Make(Txt(TEXT("TerminalsDispatch.Status.NoTeam"), LOCTEXT("StatusNoTeam", "NO TEAM")), true);
	}
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Recall))
	{
		FGuid MissionId;
		FDispatchActiveMission Mission;
		if (!FGuid::Parse(Command.Link.ToString(), MissionId) || !Dispatch->TryGetActiveMission(MissionId, Mission))
		{
			return FTerminalCommandStatus();
		}
		return FTerminalCommandStatus::Make(MissionStage(Mission.state));
	}
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Crew))
	{
		return FTerminalCommandStatus::Make(FText::Format(Txt(TEXT("TerminalsDispatch.Status.Ready"), LOCTEXT("StatusReady", "{0} READY")),
			FText::AsNumber(Dispatch->GetAvailableAgents().Num())));
	}
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Request) && Command.Target.IsValid())
	{
		const float Days = Dispatch->GetDaysOfSupply(Command.Target);
		return FTerminalCommandStatus::Make(StoreText(*Dispatch, Command.Target), Days >= 0.f && Days < 1.f);
	}
	return FTerminalCommandStatus();
}

#undef LOCTEXT_NAMESPACE
