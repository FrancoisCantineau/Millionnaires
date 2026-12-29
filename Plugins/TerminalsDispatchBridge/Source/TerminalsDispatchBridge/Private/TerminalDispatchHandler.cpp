#include "TerminalDispatchHandler.h"

#include "Dispatch/Core/DispatchServices.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "TerminalActor.h"
#include "TerminalDispatchFile.h"
#include "TerminalSubsystem.h"
#include "TerminalsDispatchTags.h"
#include "TerminalsDispatchText.h"

#define LOCTEXT_NAMESPACE "TerminalsDispatch"

using namespace TerminalsDispatchText;

namespace TerminalsDispatchPrivate
{
	static const TCHAR* AgentSeparator = TEXT("|");
	static const TCHAR* ReadPrefix = TEXT("Dispatch.Read.");
	/** Radio lines quoted in a report. */
	static constexpr int32 QuotedLines = 4;

	static FName ReadKey(const FGuid& MissionId)
	{
		return FName(*(ReadPrefix + MissionId.ToString()));
	}

	static bool IsRead(const UObject* WorldContext, const FGuid& MissionId)
	{
		const UTerminalSubsystem* Terminals = UTerminalSubsystem::Get(WorldContext);
		int32 Value = 0;
		return Terminals && Terminals->GetValue(ReadKey(MissionId), Value);
	}

	/** Remembers that the report was read, forgets the reports the Dispatch no longer keeps. */
	static void MarkRead(const UObject* WorldContext, const UDispatchSubsystem& Dispatch, const FGuid& MissionId)
	{
		UTerminalSubsystem* Terminals = UTerminalSubsystem::Get(WorldContext);
		if (!Terminals)
		{
			return;
		}
		TSet<FName> Kept;
		for (const FDispatchMissionReport& Report : Dispatch.GetReports())
		{
			Kept.Add(ReadKey(Report.MissionId));
		}
		TArray<FName> Old;
		for (const TPair<FName, int32>& Pair : Terminals->GetValues())
		{
			if (Pair.Key.ToString().StartsWith(ReadPrefix) && !Kept.Contains(Pair.Key))
			{
				Old.Add(Pair.Key);
			}
		}
		for (const FName& Key : Old)
		{
			Terminals->ClearValue(Key);
		}
		Terminals->SetValue(ReadKey(MissionId), 1);
	}

	static const FDispatchMissionReport* FindReport(const TArray<FDispatchMissionReport>& Reports, const FName& Link)
	{
		FGuid MissionId;
		return FGuid::Parse(Link.ToString(), MissionId)
			? Reports.FindByPredicate([&MissionId](const FDispatchMissionReport& Report) { return Report.MissionId == MissionId; })
			: nullptr;
	}

	static FText ReportName(const FDispatchMissionReport& Report)
	{
		const UDispatchMissionDefinition* Definition = Report.Definition.LoadSynchronous();
		const FText Title = Definition ? Definition->title : FText::GetEmpty();
		return Report.Target.ZoneName.IsEmpty() ? Title : FText::Format(LOCTEXT("OfferName", "{0} - {1}"), Title, Report.Target.ZoneName);
	}

	static TSoftObjectPtr<UObject> ItemFromLink(const FName& Link)
	{
		return Link.IsNone() ? TSoftObjectPtr<UObject>() : TSoftObjectPtr<UObject>(FSoftObjectPath(Link.ToString()));
	}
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
	Pick.Agents = PickBestTeam(Dispatch, Offer, Pick.Chance01);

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

void UTerminalDispatchHandler::ListOffers(const UDispatchSubsystem& Dispatch, bool bUrgentOnly, TArray<FTerminalEntry>& Out) const
{
	TSet<FGuid> Current;
	for (const FDispatchMissionOffer& Offer : Dispatch.GetOffers())
	{
		Current.Add(Offer.offerId);
		if (!Offer.definition || (bUrgentOnly && !Offer.definition->bScriptOnly))
		{
			continue;
		}
		if (Offer.missionMode == EDispatchMissionMode::FPS)
		{
			// Not for a team: only shown if the player can do something about it.
			FText Reason;
			if (!Dispatch.CanPlayerTakeOffer(Offer.offerId, Reason) && Reason.IsEmpty())
			{
				continue;
			}
		}
		TObjectPtr<UTerminalStep_DispatchFile>& Sheet = Sheets.FindOrAdd(Offer.offerId);
		if (!Sheet)
		{
			Sheet = NewObject<UTerminalStep_DispatchFile>(const_cast<UTerminalDispatchHandler*>(this));
			Sheet->OfferId = Offer.offerId;
		}
		FTerminalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = bUrgentOnly
			? FText::Format(Txt(TEXT("TerminalsDispatch.Urgent"), LOCTEXT("Urgent", "CREW: {0}")), OfferName(Offer))
			: OfferName(Offer);
		Entry.Command.Command = TerminalsDispatchTags::Terminal_Command_Dispatch_Send;
		Entry.Command.Link = FName(*Offer.offerId.ToString());
		Entry.Step = Sheet;
	}
	for (auto It = Sheets.CreateIterator(); It; ++It)
	{
		if (!Current.Contains(It.Key()))
		{
			It.RemoveCurrent();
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
		if (!Dispatch.CanRequestResource(Resource))
		{
			continue; // stored, but no mission brings it back
		}
		FTerminalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = ResourceName(Resource);
		Entry.Command.Command = TerminalsDispatchTags::Terminal_Command_Dispatch_Request;
		Entry.Command.Target = Resource;
	}
}

int32 UTerminalDispatchHandler::CountUnread(const UObject* WorldContext, const UDispatchSubsystem& Dispatch) const
{
	int32 Unread = 0;
	for (const FDispatchMissionReport& Report : Dispatch.GetReports())
	{
		Unread += IsRead(WorldContext, Report.MissionId) ? 0 : 1;
	}
	return Unread;
}

void UTerminalDispatchHandler::ListReports(const UDispatchSubsystem& Dispatch, TArray<FTerminalEntry>& Out) const
{
	const TArray<FDispatchMissionReport> Reports = Dispatch.GetReports();
	for (int32 Index = Reports.Num() - 1; Index >= 0; --Index)
	{
		FTerminalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = ReportName(Reports[Index]);
		Entry.Command.Command = TerminalsDispatchTags::Terminal_Command_Dispatch_Report;
		Entry.Command.Link = FName(*Reports[Index].MissionId.ToString());
		Entry.Command.Delay = 0.f;
	}
}

void UTerminalDispatchHandler::ListDeposit(const UDispatchSubsystem& Dispatch, AActor* User, TArray<FTerminalEntry>& Out) const
{
	UDispatchLoadoutService* Loadout = Dispatch.GetLoadoutService();
	if (!Loadout || !User)
	{
		return;
	}
	TArray<FDispatchHaulEntry> Carried;
	Loadout->GetPlayerItems(User, Carried);
	const auto AddLine = [&Out](const FText& Label, const FName& Link)
	{
		FTerminalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = Label;
		Entry.Command.Command = TerminalsDispatchTags::Terminal_Command_Dispatch_Deposit;
		Entry.Command.Link = Link;
	};
	int32 Supplies = 0;
	for (const FDispatchHaulEntry& Line : Carried)
	{
		Supplies += Line.IsResource() ? 1 : 0;
	}
	if (Supplies > 1)
	{
		AddLine(Txt(TEXT("TerminalsDispatch.DepositAll"), LOCTEXT("DepositAll", "ALL THE SUPPLIES")), NAME_None);
	}
	for (const FDispatchHaulEntry& Line : Carried)
	{
		AddLine(HaulLine(Dispatch, Line), FName(*Line.Item.ToString()));
	}
}

void UTerminalDispatchHandler::ListArmory(const UDispatchSubsystem& Dispatch, TArray<FTerminalEntry>& Out) const
{
	UDispatchLoadoutService* Loadout = Dispatch.GetLoadoutService();
	const TArray<FDispatchStockpileItem> Items = Dispatch.GetStockpileItems();
	for (int32 Index = 0; Loadout && Index < Items.Num(); ++Index)
	{
		if (!Loadout->CanPlayerCarry(Items[Index].Item))
		{
			continue;
		}
		FTerminalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = ItemName(Dispatch, Items[Index].Item);
		Entry.Command.Command = TerminalsDispatchTags::Terminal_Command_Dispatch_Take;
		Entry.Command.Link = FName(*Items[Index].Item.ToString());
		Entry.Command.Value = static_cast<float>(Index);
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
		ListOffers(*Dispatch, false, Entries);
	}
	else if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Urgent))
	{
		ListOffers(*Dispatch, true, Entries);
	}
	else if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Reports))
	{
		ListReports(*Dispatch, Entries);
	}
	else if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Deposit))
	{
		ListDeposit(*Dispatch, Context.User, Entries);
	}
	else if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Take))
	{
		ListArmory(*Dispatch, Entries);
	}
	else if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_News))
	{
		const int32 Unread = CountUnread(Context.Terminal, *Dispatch);
		if (Unread > 0)
		{
			FTerminalEntry& Entry = Entries.AddDefaulted_GetRef();
			Entry.Kind = ETerminalEntryKind::Page;
			Entry.Target = Context.Command.Link;
			Entry.Label = FText::Format(Txt(TEXT("TerminalsDispatch.News"), LOCTEXT("News", ">> {0} NEW REPORT(S) FROM THE CREW")), FText::AsNumber(Unread));
		}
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

FTerminalCommandResult UTerminalDispatchHandler::ReadReport(const UObject* WorldContext, const UDispatchSubsystem& Dispatch, const FTerminalCommand& Command) const
{
	const TArray<FDispatchMissionReport> Reports = Dispatch.GetReports();
	const FDispatchMissionReport* Report = FindReport(Reports, Command.Link);
	if (!Report)
	{
		return FTerminalCommandResult::Fail();
	}
	MarkRead(WorldContext, Dispatch, Report->MissionId);

	FTerminalCommandResult Result;
	Result.Lines.Add(FText::Format(INVTEXT("{0}: {1}"), ReportName(*Report), Outcome(Report->Outcome)));
	Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsDispatch.Report.Team"), LOCTEXT("ReportTeam", "TEAM: {0}")), Names(Dispatch, Report->AgentIds)));
	TArray<FText> Haul;
	for (const FDispatchHaulEntry& Line : Report->Haul)
	{
		if (Line.IsResource() || Line.IsItem())
		{
			Haul.Add(HaulLine(Dispatch, Line));
		}
	}
	if (Haul.Num() > 0)
	{
		Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsDispatch.Report.Haul"), LOCTEXT("ReportHaul", "BROUGHT BACK: {0}")), FText::Join(FText::FromString(TEXT(", ")), Haul)));
	}
	for (const FDispatchCasualty& Casualty : Report->Casualties)
	{
		const FText Name = Dispatch.GetAgentDisplayName(Casualty.AgentId);
		if (Casualty.Status == EDispatchAgentStatus::Missing || Casualty.Status == EDispatchAgentStatus::Dead)
		{
			Result.Lines.Add(FText::Format(INVTEXT("{0}: {1}"), Name, AgentStatus(Casualty.Status)));
		}
		else if (Casualty.HealthLost01 >= 0.01f)
		{
			Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsDispatch.Report.Hurt"), LOCTEXT("ReportHurt", "{0}: HURT, {1} % HEALTH LOST")), Name, Percent(Casualty.HealthLost01)));
		}
	}
	const int32 FirstLine = FMath::Max(0, Report->Log.Num() - QuotedLines);
	for (int32 Index = FirstLine; Index < Report->Log.Num(); ++Index)
	{
		if (Index == FirstLine)
		{
			Result.Lines.Add(INVTEXT(" "));
		}
		Result.Lines.Add(FText::Format(INVTEXT("- {0}"), Report->Log[Index].Text));
	}
	return Result;
}

FTerminalCommandResult UTerminalDispatchHandler::Deposit(UDispatchSubsystem& Dispatch, AActor* User, const FTerminalCommand& Command) const
{
	TArray<FText> Moved;
	for (const FDispatchHaulEntry& Line : Dispatch.DepositFromPlayer(User, ItemFromLink(Command.Link)))
	{
		Moved.Add(HaulLine(Dispatch, Line));
	}
	return Moved.Num() > 0
		? FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsDispatch.Deposited"), LOCTEXT("Deposited", "IN STORE: {0}.")), FText::Join(FText::FromString(TEXT(", ")), Moved)))
		: FTerminalCommandResult::Fail(Txt(TEXT("TerminalsDispatch.NothingToDeposit"), LOCTEXT("NothingToDeposit", "NOTHING TO HAND OVER.")));
}

FTerminalCommandResult UTerminalDispatchHandler::TakeGear(UDispatchSubsystem& Dispatch, AActor* User, const FTerminalCommand& Command) const
{
	UDispatchLoadoutService* Loadout = Dispatch.GetLoadoutService();
	const TSoftObjectPtr<UObject> Item = ItemFromLink(Command.Link);
	const TArray<FDispatchStockpileItem> Items = Dispatch.GetStockpileItems();
	int32 Index = FMath::RoundToInt(Command.Value);
	if (!Items.IsValidIndex(Index) || Items[Index].Item != Item)
	{
		// The armory moved while the line was on screen.
		Index = Items.IndexOfByPredicate([&Item](const FDispatchStockpileItem& Line) { return Line.Item == Item; });
	}
	if (!Loadout || !User || Index == INDEX_NONE)
	{
		return FTerminalCommandResult::Fail(Txt(TEXT("TerminalsDispatch.GearGone"), LOCTEXT("GearGone", "NO LONGER IN THE ARMORY.")));
	}
	return Loadout->GivePlayerItem(User, Index)
		? FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsDispatch.GearTaken"), LOCTEXT("GearTaken", "LOCKER OPEN: {0}.")), ItemName(Dispatch, Item)))
		: FTerminalCommandResult::Fail(Txt(TEXT("TerminalsDispatch.NoRoom"), LOCTEXT("NoRoom", "NO ROOM IN YOUR POCKETS.")));
}

FTerminalCommandResult UTerminalDispatchHandler::Request(UDispatchSubsystem& Dispatch, const FTerminalCommand& Command) const
{
	FText Reason;
	FDispatchMissionOffer Offer;
	FGuid OfferId = Dispatch.RequestMissionForResource(Command.Target, Reason);
	if (OfferId.IsValid() && Dispatch.TryGetOffer(OfferId, Offer) && Offer.definition)
	{
		return FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsDispatch.Found"), LOCTEXT("Found", "ADDED TO THE BOARD: {0}.")), OfferName(Offer)));
	}
	// Nothing within reach any more: go farther.
	FText Unused;
	OfferId = Dispatch.RequestExploration(Unused);
	if (OfferId.IsValid() && Dispatch.TryGetOffer(OfferId, Offer) && Offer.definition)
	{
		FTerminalCommandResult Result = FTerminalCommandResult::Ok(Reason);
		Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsDispatch.GoFarther"), LOCTEXT("GoFarther", "WE NEED TO GO FARTHER. ADDED TO THE BOARD: {0}.")), OfferName(Offer)));
		return Result;
	}
	return FTerminalCommandResult::Fail(Reason);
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
		if (Agent.IsInCrew())
		{
			FText Title;
			TArray<FDispatchAgentTrait> Traits;
			Dispatch.GetCrewService()->DescribeAgent(Agent.AgentId, nullptr, FDispatchMissionTarget(), TArray<FName>(), Title, Traits);
			TArray<FText> Parts = { Title };
			for (const FDispatchAgentTrait& Trait : Traits)
			{
				if (!Title.ToString().Contains(Trait.Name.ToString()))
				{
					Parts.Add(FText::Format(INVTEXT("{0} {1}"), FText::FromString(Trait.Good < 0 ? TEXT("-") : TEXT("+")), Trait.Name));
				}
			}
			Result.Lines.Add(FText::Format(INVTEXT("   {0}"), FText::Join(FText::FromString(TEXT("  ")), Parts)));
		}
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
		return Request(*Dispatch, Command);
	}
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Report))
	{
		return ReadReport(Context.Terminal, *Dispatch, Command);
	}
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Deposit))
	{
		return Deposit(*Dispatch, Context.User, Command);
	}
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Take))
	{
		return TakeGear(*Dispatch, Context.User, Command);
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
		if (Offer.missionMode == EDispatchMissionMode::FPS)
		{
			return FTerminalCommandStatus::Make(Txt(TEXT("TerminalsDispatch.Status.ForYou"), LOCTEXT("StatusForYou", "FOR YOU")));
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
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Report))
	{
		const TArray<FDispatchMissionReport> Reports = Dispatch->GetReports();
		const FDispatchMissionReport* Report = FindReport(Reports, Command.Link);
		return Report ? FTerminalCommandStatus::Make(Outcome(Report->Outcome), !IsRead(Context.Terminal, Report->MissionId)) : FTerminalCommandStatus();
	}
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Take))
	{
		const TArray<FDispatchStockpileItem> Items = Dispatch->GetStockpileItems();
		const int32 Index = FMath::RoundToInt(Command.Value);
		return Items.IsValidIndex(Index) ? FTerminalCommandStatus::Make(FText::AsNumber(Items[Index].Count)) : FTerminalCommandStatus();
	}
	if (Tag.MatchesTagExact(TerminalsDispatchTags::Terminal_Command_Dispatch_Request) && Command.Target.IsValid())
	{
		const float Days = Dispatch->GetDaysOfSupply(Command.Target);
		return FTerminalCommandStatus::Make(StoreText(*Dispatch, Command.Target), Days >= 0.f && Days < 1.f);
	}
	return FTerminalCommandStatus();
}

#undef LOCTEXT_NAMESPACE
