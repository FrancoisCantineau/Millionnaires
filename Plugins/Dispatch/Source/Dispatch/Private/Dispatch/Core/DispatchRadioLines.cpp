#include "Dispatch/Core/DispatchRadioLines.h"

#define LOCTEXT_NAMESPACE "DispatchRadio"

namespace
{
	void FillIfEmpty(TArray<FDispatchRadioLine>& Lines, std::initializer_list<FText> Defaults)
	{
		if (Lines.Num() > 0)
		{
			return;
		}
		for (const FText& Text : Defaults)
		{
			FDispatchRadioLine& Line = Lines.AddDefaulted_GetRef();
			Line.Text = Text;
		}
	}
}

void UDispatchRadioLines::FillMissingWithDefaults()
{
	FillIfEmpty(Departure, {
		LOCTEXT("Departure1", "{Agent}: Leaving now. Heading for {Zone}."),
		LOCTEXT("Departure2", "{Agent}: Door's open. We're going in."),
	});
	FillIfEmpty(Arrival, {
		LOCTEXT("Arrival1", "{Agent}: We're at {Zone}. It's dark in here."),
		LOCTEXT("Arrival2", "{Agent}: Made it to {Zone}. Starting now."),
	});
	FillIfEmpty(WorkSuccess, {
		LOCTEXT("Success1", "{Agent}: Got it. {Amount} {Resource}. Coming back."),
		LOCTEXT("Success2", "{Agent}: Done here. We're heading back."),
	});
	FillIfEmpty(WorkPartial, {
		LOCTEXT("Partial1", "{Agent}: Not everything, but it's something. Coming back."),
	});
	FillIfEmpty(WorkFailure, {
		LOCTEXT("Failure1", "{Agent}: Nothing. We couldn't do it. Coming back."),
	});
	FillIfEmpty(ZoneEmpty, {
		LOCTEXT("Empty1", "{Agent}: There's almost nothing left in {Zone}. We'll have to look further next time."),
	});
	FillIfEmpty(BackInShip, {
		LOCTEXT("Back1", "{Agent}: We're back. Close the door behind us."),
	});
	FillIfEmpty(AgentLost, {
		LOCTEXT("Lost1", "We lost {Agent}. I'm not going back for them."),
		LOCTEXT("Lost2", "{Agent} isn't answering anymore."),
	});
	FillIfEmpty(SignalLost, {
		LOCTEXT("Signal1", "No signal from the team in {Zone}."),
	});
	FillIfEmpty(Recalled, {
		LOCTEXT("Recalled1", "{Agent}: Copy. Turning back."),
	});
	FillIfEmpty(Refusal, {
		LOCTEXT("Refusal1", "{Agent}: No. I'm not going out there again. Not now."),
	});
	FillIfEmpty(LowSupply, {
		LOCTEXT("Low1", "Stores: {Resource} for about {Amount} day(s)."),
	});
	FillIfEmpty(Recruited, {
		LOCTEXT("Recruited1", "{Agent} joins the crew."),
	});
	FillIfEmpty(AgentInjured, {
		LOCTEXT("Injured1", "{Agent}: I'm hit! I'm hit..."),
		LOCTEXT("Injured2", "{Agent} is hurt."),
	});
	FillIfEmpty(GearBroken, {
		LOCTEXT("Broken1", "{Agent}: My {Resource} is done. Useless now."),
	});
	FillIfEmpty(SupplyOut, {
		LOCTEXT("Out1", "Stores: no {Resource} left. The crew is going without."),
	});
	FillIfEmpty(Panic, {
		LOCTEXT("Panic1", "{Agent}: I can't... I can't breathe in here. Something's moving!"),
		LOCTEXT("Panic2", "{Agent}: We shouldn't be here. We have to go back. NOW."),
	});
	FillIfEmpty(Fled, {
		LOCTEXT("Fled1", "{Agent} just ran off. I'm not chasing them in the dark."),
	});
	FillIfEmpty(Resting, {
		LOCTEXT("Resting1", "{Agent}: Wake me up if anything happens. Anything."),
	});
	FillIfEmpty(AgentFound, {
		LOCTEXT("Found1", "{Agent} is back. Alive."),
	});
}

FName UDispatchRadioLines::FindListName(const TArray<FDispatchRadioLine>& Lines) const
{
	const TPair<const TArray<FDispatchRadioLine>*, FName> Lists[] = {
		{ &Departure, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, Departure) },
		{ &Arrival, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, Arrival) },
		{ &WorkSuccess, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, WorkSuccess) },
		{ &WorkPartial, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, WorkPartial) },
		{ &WorkFailure, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, WorkFailure) },
		{ &ZoneEmpty, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, ZoneEmpty) },
		{ &BackInShip, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, BackInShip) },
		{ &AgentLost, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, AgentLost) },
		{ &SignalLost, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, SignalLost) },
		{ &Recalled, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, Recalled) },
		{ &Refusal, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, Refusal) },
		{ &LowSupply, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, LowSupply) },
		{ &Recruited, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, Recruited) },
		{ &AgentInjured, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, AgentInjured) },
		{ &GearBroken, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, GearBroken) },
		{ &SupplyOut, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, SupplyOut) },
		{ &Panic, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, Panic) },
		{ &Fled, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, Fled) },
		{ &Resting, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, Resting) },
		{ &AgentFound, GET_MEMBER_NAME_CHECKED(UDispatchRadioLines, AgentFound) },
	};
	for (const TPair<const TArray<FDispatchRadioLine>*, FName>& List : Lists)
	{
		if (List.Key == &Lines)
		{
			return List.Value;
		}
	}
	return NAME_None;
}

FText UDispatchRadioLines::GetResourceName(FGameplayTag Resource) const
{
	for (FGameplayTag Tag = Resource; Tag.IsValid(); Tag = Tag.RequestDirectParent())
	{
		if (const FText* Name = ResourceNames.Find(Tag))
		{
			if (!Name->IsEmpty())
			{
				return *Name;
			}
		}
	}
	FString Name = Resource.ToString();
	int32 Dot = INDEX_NONE;
	if (Name.FindLastChar(TEXT('.'), Dot))
	{
		Name.RightChopInline(Dot + 1);
	}
	return FText::FromString(Name);
}

#undef LOCTEXT_NAMESPACE
