#include "TerminalDispatchFile.h"

#include "Input/PlayerDevice.h"
#include "Dispatch/Agents/DispatchAgentProfile.h"
#include "Dispatch/Core/DispatchServices.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "TerminalActor.h"
#include "TerminalSession.h"
#include "TerminalsDispatchText.h"

#define LOCTEXT_NAMESPACE "TerminalsDispatch"

using namespace TerminalsDispatchText;

namespace TerminalDispatchFilePrivate
{
	static UDispatchSubsystem* FindDispatch(const UTerminalSession* Session)
	{
		return Session ? UDispatchSubsystem::Get(Session->GetTerminal()) : nullptr;
	}

	static FTerminalLine MakeLine(const UTerminalSession& Session, const FText& Left, const FText& Right, ETerminalLineStyle Style, ETerminalLineStyle RightStyle)
	{
		FTerminalLine Line;
		Line.RightText = Session.Display(Right).Left(FMath::Max(8, Session.GetColumns() / 2 + 4));
		Line.Text = Session.Display(Left).Left(FMath::Max(0, Session.GetColumns() - Line.RightText.Len() - 2));
		Line.Style = Style;
		Line.RightStyle = RightStyle;
		return Line;
	}

	static void AddWrapped(const UTerminalSession& Session, const FText& Text, ETerminalLineStyle Style, int32 MaxLines, TArray<FTerminalLine>& Out)
	{
		if (Text.IsEmpty())
		{
			return;
		}
		const TArray<FString> Lines = Session.Wrap(Session.Display(Text));
		for (int32 Index = 0; Index < FMath::Min(MaxLines, Lines.Num()); ++Index)
		{
			// A cut sentence says so.
			const bool bCut = Index == MaxLines - 1 && Lines.Num() > MaxLines;
			Out.Add(FTerminalLine(bCut ? Lines[Index].Left(FMath::Max(0, Session.GetColumns() - 3)) + TEXT("...") : Lines[Index], Style));
		}
	}

	static int32 GetSlots(const UDispatchSubsystem& Dispatch, FName Agent)
	{
		const UDispatchAgentProfile* Profile = Dispatch.GetAgentProfile(Agent);
		return Profile ? Profile->MaxLoadoutSlots : 2;
	}

	static FText GearNames(const UDispatchSubsystem& Dispatch, const FDispatchAgentState& Agent)
	{
		TArray<FText> Parts;
		for (const FDispatchLoadoutEntry& Entry : Agent.Loadout)
		{
			Parts.Add(ItemName(Dispatch, Entry.Item));
		}
		return Parts.Num() > 0 ? FText::Join(FText::FromString(TEXT(", ")), Parts) : Txt(TEXT("TerminalsDispatch.File.Unarmed"), LOCTEXT("Unarmed", "NOTHING"));
	}

	/** First row shown so that Cursor stays in a window of Size rows out of Count. */
	static int32 WindowStart(int32 Cursor, int32 Count, int32 Size)
	{
		return FMath::Clamp(Cursor - Size / 2, 0, FMath::Max(0, Count - Size));
	}

	/** "Mechanic, level 2" and how tired they are. */
	static FTerminalLine AgentTitleLine(const UTerminalSession& Session, const FDispatchAgentState& Agent, const FText& Title)
	{
		return MakeLine(Session, Title,
			FText::Format(Txt(TEXT("TerminalsDispatch.File.Fatigue"), LOCTEXT("Fatigue", "FATIGUE {0}")), Percent(Agent.Fatigue01)),
			ETerminalLineStyle::Normal, Agent.Fatigue01 >= 0.6f ? ETerminalLineStyle::Alert : ETerminalLineStyle::Normal);
	}

	static FText TraitName(const FDispatchAgentTrait& Trait)
	{
		return FText::Format(INVTEXT("{0} {1}"), FText::FromString(Trait.Good < 0 ? TEXT("-") : TEXT("+")), Trait.Name);
	}

	/** What matters about this one for this mission, on one line. The job is already in the title. */
	static FText TraitsThatCount(const TArray<FDispatchAgentTrait>& Traits, const FText& Title)
	{
		TArray<FText> Parts;
		for (const FDispatchAgentTrait& Trait : Traits)
		{
			if (Trait.bCountsHere && !Title.ToString().Contains(Trait.Name.ToString()))
			{
				Parts.Add(TraitName(Trait));
			}
		}
		return FText::Join(FText::FromString(TEXT("  ")), Parts);
	}

	static FText Marked(bool bSelected, const FText& Text)
	{
		return FText::Format(INVTEXT("{0} {1}"), FText::FromString(bSelected ? TEXT(">") : TEXT(" ")), Text);
	}
}

using namespace TerminalDispatchFilePrivate;

// ---------------------------------------------------------------------------------------------
// Flow

void UTerminalStep_DispatchFile::Begin_Implementation(UTerminalSession* Session)
{
	Pane = EPane::Team;
	Team.Reset();
	Notice = FText::GetEmpty();
	const UDispatchSubsystem* Dispatch = FindDispatch(Session);
	FDispatchMissionOffer Offer;
	if (!Dispatch || !Dispatch->TryGetOffer(OfferId, Offer) || !Offer.definition)
	{
		return; // Tick says so
	}
	float Chance = 0.f;
	Team = PickBestTeam(*Dispatch, Offer, Chance);
	const TArray<FSheetRow> Rows = GetRows(*Dispatch, Offer);
	Cursor = FMath::Max(0, Rows.IndexOfByPredicate([](const FSheetRow& Row) { return Row.Kind == ERow::Send || Row.Kind == ERow::Myself; }));
}

ETerminalStepState UTerminalStep_DispatchFile::Tick_Implementation(UTerminalSession* Session, float /*DeltaSeconds*/)
{
	const UDispatchSubsystem* Dispatch = FindDispatch(Session);
	if (!Dispatch)
	{
		return ETerminalStepState::Failed;
	}
	if (Pane == EPane::Result)
	{
		return ETerminalStepState::Running;
	}
	FDispatchMissionOffer Offer;
	if (!Dispatch->TryGetOffer(OfferId, Offer) || !Offer.definition)
	{
		ShowResult(Txt(TEXT("TerminalsDispatch.Gone"), LOCTEXT("Gone", "THIS MISSION IS NO LONGER OFFERED.")), false);
		return ETerminalStepState::Running;
	}
	DropUnavailable(*Dispatch);
	return ETerminalStepState::Running;
}

void UTerminalStep_DispatchFile::DropUnavailable(const UDispatchSubsystem& Dispatch)
{
	Team.RemoveAll([&Dispatch](const FName& Agent)
	{
		FText Unused;
		return !Dispatch.CanAgentGo(Agent, Unused);
	});
}

ETerminalStepState UTerminalStep_DispatchFile::HandleKey_Implementation(UTerminalSession* Session, ETerminalKey Key, const FString& /*Char*/)
{
	if (Key == ETerminalKey::None || Key == ETerminalKey::Char)
	{
		return ETerminalStepState::Running;
	}
	if (Pane == EPane::Result)
	{
		return ETerminalStepState::Failed; // back to the menu
	}
	UDispatchSubsystem* Dispatch = FindDispatch(Session);
	FDispatchMissionOffer Offer;
	if (!Dispatch || !Dispatch->TryGetOffer(OfferId, Offer) || !Offer.definition)
	{
		return ETerminalStepState::Running; // the next tick tells the player
	}
	const TArray<FSheetRow> Rows = GetRows(*Dispatch, Offer);
	Cursor = FMath::Clamp(Cursor, 0, FMath::Max(0, Rows.Num() - 1));
	Notice = FText::GetEmpty();

	switch (Key)
	{
	case ETerminalKey::Up:
		Cursor = Rows.Num() > 0 ? (Cursor + Rows.Num() - 1) % Rows.Num() : 0;
		break;
	case ETerminalKey::Down:
		Cursor = Rows.Num() > 0 ? (Cursor + 1) % Rows.Num() : 0;
		break;
	case ETerminalKey::Right:
		if (Pane == EPane::Team && Rows.IsValidIndex(Cursor) && Rows[Cursor].Kind == ERow::Agent)
		{
			FDispatchAgentState Agent;
			if (Dispatch->GetAgentState(Rows[Cursor].Agent, Agent) && Agent.IsInShip())
			{
				GearAgent = Agent.AgentId;
				TeamCursor = Cursor;
				Cursor = 0;
				Pane = EPane::Gear;
			}
			else
			{
				Notice = Txt(TEXT("TerminalsDispatch.File.NotHere"), LOCTEXT("NotHere", "NOT IN THE SHIP: NOTHING CAN BE HANDED OVER."));
			}
		}
		break;
	case ETerminalKey::Left:
	case ETerminalKey::Erase:
		if (Pane == EPane::Gear)
		{
			Pane = EPane::Team;
			Cursor = TeamCursor;
			break;
		}
		return ETerminalStepState::Failed;
	case ETerminalKey::Enter:
		if (Rows.IsValidIndex(Cursor))
		{
			const FSheetRow Row = Rows[Cursor];
			Activate(*Dispatch, Offer, Row);
		}
		break;
	default:
		break;
	}
	return ETerminalStepState::Running;
}

TArray<UTerminalStep_DispatchFile::FSheetRow> UTerminalStep_DispatchFile::GetRows(const UDispatchSubsystem& Dispatch, const FDispatchMissionOffer& Offer) const
{
	TArray<FSheetRow> Rows;
	if (Pane == EPane::Gear)
	{
		FDispatchAgentState Agent;
		if (Dispatch.GetAgentState(GearAgent, Agent))
		{
			for (int32 Index = 0; Index < Agent.Loadout.Num(); ++Index)
			{
				Rows.Add({ ERow::Worn, GearAgent, Index });
			}
		}
		const TArray<FDispatchStockpileItem> Items = Dispatch.GetStockpileItems();
		for (int32 Index = 0; Index < Items.Num(); ++Index)
		{
			FDispatchGearStats Stats;
			if (Dispatch.GetGearStats(Items[Index].Item, Stats))
			{
				Rows.Add({ ERow::Store, GearAgent, Index });
			}
		}
		return Rows;
	}

	// An FPS offer has no team to send.
	if (Offer.missionMode != EDispatchMissionMode::FPS)
	{
		for (const FDispatchAgentState& Agent : Dispatch.GetCrew())
		{
			if (Agent.IsInCrew())
			{
				Rows.Add({ ERow::Agent, Agent.AgentId, INDEX_NONE });
			}
		}
		Rows.Add({ ERow::Send, NAME_None, INDEX_NONE });
	}
	FText Reason;
	if (Dispatch.CanPlayerTakeOffer(OfferId, Reason) || !Reason.IsEmpty())
	{
		Rows.Add({ ERow::Myself, NAME_None, INDEX_NONE });
	}
	return Rows;
}

void UTerminalStep_DispatchFile::Activate(UDispatchSubsystem& Dispatch, const FDispatchMissionOffer& Offer, const FSheetRow& Row)
{
	switch (Row.Kind)
	{
	case ERow::Agent:
		ToggleAgent(Dispatch, Offer, Row.Agent);
		break;
	case ERow::Send:
		Send(Dispatch);
		break;
	case ERow::Myself:
		GoMyself(Dispatch);
		break;
	case ERow::Worn:
		if (!Dispatch.UnequipAgent(Row.Agent, Row.Index))
		{
			Notice = Txt(TEXT("TerminalsDispatch.File.NotHere"), LOCTEXT("NotHere", "NOT IN THE SHIP: NOTHING CAN BE HANDED OVER."));
		}
		break;
	case ERow::Store:
	{
		FDispatchAgentState Agent;
		if (Dispatch.GetAgentState(Row.Agent, Agent) && Agent.Loadout.Num() >= GetSlots(Dispatch, Row.Agent))
		{
			Notice = Txt(TEXT("TerminalsDispatch.File.HandsFull"), LOCTEXT("HandsFull", "HANDS FULL: TAKE SOMETHING BACK FIRST."));
		}
		else if (Dispatch.EquipAgentFromStockpile(Row.Agent, Row.Index))
		{
			// The lists shift by one line: stay on the store line just used.
			++Cursor;
		}
		else
		{
			Notice = Txt(TEXT("TerminalsDispatch.File.NotHere"), LOCTEXT("NotHere", "NOT IN THE SHIP: NOTHING CAN BE HANDED OVER."));
		}
		break;
	}
	}
}

void UTerminalStep_DispatchFile::ToggleAgent(const UDispatchSubsystem& Dispatch, const FDispatchMissionOffer& Offer, FName Agent)
{
	if (Team.Remove(Agent) > 0)
	{
		return;
	}
	FText Reason;
	if (!Dispatch.CanAgentGo(Agent, Reason))
	{
		Notice = Reason;
		return;
	}
	if (Team.Num() >= FMath::Max(1, Offer.definition->successModel.maxAgents))
	{
		Notice = Txt(TEXT("TerminalsDispatch.File.TeamFull"), LOCTEXT("TeamFull", "TEAM FULL: LEAVE SOMEONE HERE FIRST."));
		return;
	}
	Team.Add(Agent);
}

void UTerminalStep_DispatchFile::Send(UDispatchSubsystem& Dispatch)
{
	if (Team.Num() == 0)
	{
		Notice = Txt(TEXT("TerminalsDispatch.File.PickSomeone"), LOCTEXT("PickSomeone", "CHOOSE WHO GOES FIRST."));
		return;
	}
	FText Reason;
	if (!Dispatch.CanAcceptOffer(OfferId, Team, Reason))
	{
		Notice = Reason;
		return;
	}
	const FText Sent = Names(Dispatch, Team);
	if (Dispatch.AcceptOffer(OfferId, Team).IsValid())
	{
		ShowResult(FText::Format(Txt(TEXT("TerminalsDispatch.Sent"), LOCTEXT("Sent", "TEAM ON ITS WAY: {0}.")), Sent), true);
	}
	else
	{
		// Someone refused to go: they say why on the radio.
		ShowResult(Txt(TEXT("TerminalsDispatch.Refused"), LOCTEXT("Refused", "THE TEAM REFUSES TO GO.")), false);
	}
}

void UTerminalStep_DispatchFile::GoMyself(UDispatchSubsystem& Dispatch)
{
	FText Message;
	if (Dispatch.PlayerTakeOffer(OfferId, Message))
	{
		ShowResult(Message.IsEmpty() ? Txt(TEXT("TerminalsDispatch.File.Yours"), LOCTEXT("Yours", "THIS ONE IS YOURS.")) : Message, true);
	}
	else
	{
		Notice = Message.IsEmpty() ? Txt(TEXT("TerminalsDispatch.File.CannotGo"), LOCTEXT("CannotGo", "NOT NOW.")) : Message;
	}
}

void UTerminalStep_DispatchFile::ShowResult(const FText& Text, bool bGood)
{
	Pane = EPane::Result;
	ResultText = Text;
	bResultGood = bGood;
}

// ---------------------------------------------------------------------------------------------
// Screen

FText UTerminalStep_DispatchFile::GetFooter_Implementation() const
{
	if (PlayerDevice::IsUsingGamepad())
	{
		const FText Accept = PlayerDevice::GetKeyName(EKeys::Gamepad_FaceButton_Bottom);
		switch (Pane)
		{
		case EPane::Team: return FText::Format(Txt(TEXT("TerminalsDispatch.File.FooterTeam.Pad"), LOCTEXT("FooterTeamPad", "{0}: CHOOSE   RIGHT: GEAR   LEFT: BACK")), Accept);
		case EPane::Gear: return FText::Format(Txt(TEXT("TerminalsDispatch.File.FooterGear.Pad"), LOCTEXT("FooterGearPad", "{0}: GIVE / TAKE BACK   LEFT: TEAM")), Accept);
		default: return FText::Format(Txt(TEXT("TerminalsDispatch.File.FooterResult.Pad"), LOCTEXT("FooterResultPad", "{0}: BACK")), Accept);
		}
	}
	switch (Pane)
	{
	case EPane::Team: return Txt(TEXT("TerminalsDispatch.File.FooterTeam"), LOCTEXT("FooterTeam", "ENTER: CHOOSE   RIGHT: GEAR   LEFT: BACK"));
	case EPane::Gear: return Txt(TEXT("TerminalsDispatch.File.FooterGear"), LOCTEXT("FooterGear", "ENTER: GIVE / TAKE BACK   LEFT: TEAM"));
	default: return Txt(TEXT("TerminalsDispatch.File.FooterResult"), LOCTEXT("FooterResult", "ENTER: BACK"));
	}
}

TArray<FTerminalLine> UTerminalStep_DispatchFile::BuildLines_Implementation(const UTerminalSession* Session) const
{
	TArray<FTerminalLine> Lines;
	const UDispatchSubsystem* Dispatch = FindDispatch(Session);
	if (!Session || !Dispatch)
	{
		return Lines;
	}
	FDispatchMissionOffer Offer;
	if (Pane == EPane::Result)
	{
		Lines.Add(FTerminalLine());
		AddWrapped(*Session, ResultText, bResultGood ? ETerminalLineStyle::Bright : ETerminalLineStyle::Alert, 8, Lines);
	}
	else if (Dispatch->TryGetOffer(OfferId, Offer) && Offer.definition)
	{
		if (Pane == EPane::Gear)
		{
			BuildGear(*Session, *Dispatch, Offer, Lines);
		}
		else
		{
			BuildTeam(*Session, *Dispatch, Offer, Lines);
		}
	}
	return Lines;
}

void UTerminalStep_DispatchFile::BuildTeam(const UTerminalSession& Session, const UDispatchSubsystem& Dispatch, const FDispatchMissionOffer& Offer, TArray<FTerminalLine>& Out) const
{
	const UDispatchMissionDefinition& Definition = *Offer.definition;
	Out.Add(FTerminalLine(Session.Display(OfferName(Offer)).Left(Session.GetColumns()), ETerminalLineStyle::Bright));
	AddWrapped(Session, Definition.description, ETerminalLineStyle::Dim, 2, Out);

	Out.Add(MakeLine(Session,
		FText::Format(Txt(TEXT("TerminalsDispatch.File.Danger"), LOCTEXT("Danger", "DANGER {0} %")), Percent(Offer.target.Danger01)),
		FText::Format(Txt(TEXT("TerminalsDispatch.File.TimeLeft"), LOCTEXT("TimeLeft", "OFFER STANDS {0} S")), FText::AsNumber(FMath::Max(0, FMath::CeilToInt(Offer.timeRemainingSec)))),
		ETerminalLineStyle::Normal, ETerminalLineStyle::Dim));
	if (Offer.target.Resource.IsValid())
	{
		Out.Add(MakeLine(Session,
			FText::Format(Txt(TEXT("TerminalsDispatch.File.OnSite"), LOCTEXT("OnSite", "ON SITE: {0} x {1}")),
				FText::AsNumber(FMath::FloorToInt(Offer.target.ResourceAvailable)), ResourceName(Offer.target.Resource)),
			FText::Format(Txt(TEXT("TerminalsDispatch.File.InStore"), LOCTEXT("InStore", "IN STORE: {0}")), StoreText(Dispatch, Offer.target.Resource)),
			ETerminalLineStyle::Normal, ETerminalLineStyle::Normal));
	}
	Out.Add(FTerminalLine());

	const TArray<FSheetRow> Rows = GetRows(Dispatch, Offer);
	const int32 Selected = FMath::Clamp(Cursor, 0, FMath::Max(0, Rows.Num() - 1));
	int32 NumAgents = 0;
	for (const FSheetRow& Row : Rows)
	{
		NumAgents += Row.Kind == ERow::Agent ? 1 : 0;
	}

	TArray<FTerminalLine> Terms;
	if (Offer.missionMode != EDispatchMissionMode::FPS)
	{
		float Chance = 0.f;
		FDispatchMissionSuccessBreakdown Breakdown;
		const bool bChance = Team.Num() > 0 && Dispatch.ComputeOfferSuccessChance(OfferId, Team, Chance, Breakdown);
		const int32 MinAgents = FMath::Max(1, Definition.successModel.minAgents);
		Out.Add(MakeLine(Session,
			FText::Format(Txt(TEXT("TerminalsDispatch.File.Team"), LOCTEXT("Team", "TEAM {0} ({1} TO {2})")), FText::AsNumber(Team.Num()),
				FText::AsNumber(MinAgents), FText::AsNumber(FMath::Max(MinAgents, Definition.successModel.maxAgents))),
			bChance ? FText::Format(Txt(TEXT("TerminalsDispatch.File.Chance"), LOCTEXT("ChanceLine", "CHANCE {0} %")), Percent(Chance)) : FText::GetEmpty(),
			ETerminalLineStyle::Bright, ETerminalLineStyle::Bright));
		if (bChance)
		{
			TArray<FText> Parts;
			for (const FDispatchChanceTerm& Term : Breakdown.terms)
			{
				const int32 Points = FMath::RoundToInt(Term.Value01 * 100.f);
				if (Points != 0)
				{
					Parts.Add(FText::Format(INVTEXT("{0} {1}"), Term.Label, Signed(Points)));
				}
			}
			AddWrapped(Session, FText::Join(FText::FromString(TEXT(", ")), Parts), ETerminalLineStyle::Dim, 3, Terms);
		}
	}

	// What is left on screen goes to the crew list, which scrolls.
	// Under it, two lines about the one under the cursor: always there, so that the sheet does not jump.
	const int32 NumDetails = NumAgents > 0 ? 2 : 0;
	const int32 Below = NumDetails + Terms.Num() + 1 + (Rows.Num() - NumAgents) + 1;
	const int32 Window = FMath::Clamp(Session.GetBodyRows() - Out.Num() - Below, 2, FMath::Max(2, NumAgents));
	const int32 First = WindowStart(FMath::Min(Selected, FMath::Max(0, NumAgents - 1)), NumAgents, Window);
	for (int32 Index = First; Index < FMath::Min(NumAgents, First + Window); ++Index)
	{
		FDispatchAgentState Agent;
		Dispatch.GetAgentState(Rows[Index].Agent, Agent);
		FText Reason;
		const bool bCanGo = Dispatch.CanAgentGo(Agent.AgentId, Reason);
		const bool bSelected = Index == Selected;
		const ETerminalLineStyle Style = bSelected ? ETerminalLineStyle::Inverse : bCanGo ? ETerminalLineStyle::Normal : ETerminalLineStyle::Dim;
		Out.Add(MakeLine(Session,
			FText::Format(INVTEXT("[{0}] {1}: {2}"), FText::FromString(Team.Contains(Agent.AgentId) ? TEXT("X") : TEXT(" ")),
				Dispatch.GetAgentDisplayName(Agent.AgentId), GearNames(Dispatch, Agent)),
			bCanGo ? FText::Format(Txt(TEXT("TerminalsDispatch.File.AgentState"), LOCTEXT("AgentState", "HEALTH {0} STRESS {1}")), Percent(Agent.Health01), Percent(Agent.Stress01)) : Reason,
			Style, Style));
	}
	if (Rows.IsValidIndex(Selected) && Rows[Selected].Kind == ERow::Agent)
	{
		FDispatchAgentState Agent;
		Dispatch.GetAgentState(Rows[Selected].Agent, Agent);
		FText Title;
		TArray<FDispatchAgentTrait> Traits;
		Dispatch.GetCrewService()->DescribeAgent(Agent.AgentId, &Definition, Offer.target, Team, Title, Traits);
		Out.Add(AgentTitleLine(Session, Agent, Title));
		Out.Add(FTerminalLine(Session.Display(TraitsThatCount(Traits, Title)).Left(Session.GetColumns()), ETerminalLineStyle::Bright));
	}
	else
	{
		for (int32 Index = 0; Index < NumDetails; ++Index)
		{
			Out.Add(FTerminalLine());
		}
	}
	Out.Append(Terms);
	Out.Add(FTerminalLine());

	for (int32 Index = NumAgents; Index < Rows.Num(); ++Index)
	{
		const bool bSelected = Index == Selected;
		FText Reason;
		const bool bPossible = Rows[Index].Kind == ERow::Send ? Dispatch.CanAcceptOffer(OfferId, Team, Reason) : Dispatch.CanPlayerTakeOffer(OfferId, Reason);
		const FText Label = Rows[Index].Kind == ERow::Send
			? Txt(TEXT("TerminalsDispatch.File.Send"), LOCTEXT("SendRow", "SEND THE TEAM"))
			: Txt(TEXT("TerminalsDispatch.File.Myself"), LOCTEXT("MyselfRow", "I'M GOING MYSELF"));
		Out.Add(FTerminalLine(Session.Display(Marked(bSelected, Label)),
			bSelected ? ETerminalLineStyle::Inverse : bPossible ? ETerminalLineStyle::Normal : ETerminalLineStyle::Dim));
	}
	if (!Notice.IsEmpty())
	{
		Out.Add(FTerminalLine(Session.Display(Notice).Left(Session.GetColumns()), ETerminalLineStyle::Alert));
	}
}

void UTerminalStep_DispatchFile::BuildGear(const UTerminalSession& Session, const UDispatchSubsystem& Dispatch, const FDispatchMissionOffer& Offer, TArray<FTerminalLine>& Out) const
{
	FDispatchAgentState Agent;
	Dispatch.GetAgentState(GearAgent, Agent);
	Out.Add(MakeLine(Session, Dispatch.GetAgentDisplayName(GearAgent),
		FText::Format(Txt(TEXT("TerminalsDispatch.File.Slots"), LOCTEXT("Slots", "CARRIES {0} OF {1}")), FText::AsNumber(Agent.Loadout.Num()), FText::AsNumber(GetSlots(Dispatch, GearAgent))),
		ETerminalLineStyle::Bright, ETerminalLineStyle::Bright));

	// Their file: what they are good and bad at. Bright = plays a part in this mission.
	FText Title;
	TArray<FDispatchAgentTrait> Traits;
	Dispatch.GetCrewService()->DescribeAgent(GearAgent, Offer.definition, Offer.target, Team, Title, Traits);
	Out.Add(AgentTitleLine(Session, Agent, Title));
	const int32 MaxFileLines = FMath::Max(2, Session.GetBodyRows() - 11);
	for (const FDispatchAgentTrait& Trait : Traits)
	{
		if (Out.Num() >= MaxFileLines)
		{
			break;
		}
		AddWrapped(Session, Trait.Description.IsEmpty() ? TraitName(Trait) : FText::Format(INVTEXT("{0}: {1}"), TraitName(Trait), Trait.Description),
			Trait.bCountsHere ? ETerminalLineStyle::Bright : ETerminalLineStyle::Dim, FMath::Min(2, MaxFileLines - Out.Num()), Out);
	}
	Out.Add(FTerminalLine());

	const TArray<FSheetRow> Rows = GetRows(Dispatch, Offer);
	const TArray<FDispatchStockpileItem> Items = Dispatch.GetStockpileItems();
	const int32 Selected = FMath::Clamp(Cursor, 0, FMath::Max(0, Rows.Num() - 1));
	// Two titles, a blank, what the piece does (2 lines), the notice.
	const int32 Window = FMath::Max(3, Session.GetBodyRows() - Out.Num() - 6);
	const int32 First = WindowStart(Selected, Rows.Num(), Window);
	FText Summary;
	ERow Section = ERow::Agent;
	for (int32 Index = First; Index < FMath::Min(Rows.Num(), First + Window); ++Index)
	{
		const FSheetRow& Row = Rows[Index];
		const bool bWorn = Row.Kind == ERow::Worn;
		if (Row.Kind != Section)
		{
			Section = Row.Kind;
			Out.Add(FTerminalLine(Session.Display(bWorn
				? Txt(TEXT("TerminalsDispatch.File.Worn"), LOCTEXT("Worn", "TAKES ALONG"))
				: Txt(TEXT("TerminalsDispatch.File.Store"), LOCTEXT("Store", "IN THE ARMORY"))), ETerminalLineStyle::Dim));
		}
		const TSoftObjectPtr<UObject> Item = bWorn ? Agent.Loadout[Row.Index].Item : Items[Row.Index].Item;
		const float Condition = bWorn ? Agent.Loadout[Row.Index].Condition01 : Items[Row.Index].Condition01;
		const bool bSelected = Index == Selected;
		const ETerminalLineStyle Style = bSelected ? ETerminalLineStyle::Inverse : ETerminalLineStyle::Normal;
		const FText Name = bWorn || Items[Row.Index].Count <= 1
			? ItemName(Dispatch, Item)
			: FText::Format(INVTEXT("{0} x {1}"), FText::AsNumber(Items[Row.Index].Count), ItemName(Dispatch, Item));
		Out.Add(MakeLine(Session, Marked(bSelected, Name),
			FText::Format(Txt(TEXT("TerminalsDispatch.File.Condition"), LOCTEXT("Condition", "CONDITION {0} %")), Percent(Condition)), Style, Style));
		if (bSelected)
		{
			FDispatchGearStats Stats;
			Dispatch.GetGearStats(Item, Stats);
			Summary = GearSummary(Stats);
		}
	}
	if (Rows.Num() == 0)
	{
		Out.Add(FTerminalLine(Session.Display(Txt(TEXT("TerminalsDispatch.File.NoGear"), LOCTEXT("NoGear", "THE ARMORY IS EMPTY."))), ETerminalLineStyle::Dim));
	}
	Out.Add(FTerminalLine());
	AddWrapped(Session, Summary, ETerminalLineStyle::Dim, 2, Out);
	if (!Notice.IsEmpty())
	{
		Out.Add(FTerminalLine(Session.Display(Notice).Left(Session.GetColumns()), ETerminalLineStyle::Alert));
	}
}

#undef LOCTEXT_NAMESPACE
