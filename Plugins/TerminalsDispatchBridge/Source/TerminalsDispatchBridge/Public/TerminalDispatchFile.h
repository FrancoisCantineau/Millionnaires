#pragma once

#include "CoreMinimal.h"
#include "TerminalStep.h"
#include "TerminalDispatchFile.generated.h"

class UDispatchSubsystem;
struct FDispatchMissionOffer;

/**
 * The sheet of a Dispatch offer: who goes, with what, and what it changes. The best team is already
 * ticked and the cursor is on "Send", so a player in a hurry presses Enter twice.
 *   Up / Down: move. Enter: tick a crew member, or send. Right: the gear of the crew member under the
 *   cursor. Left: back.
 * The sheet sends the team itself, so the entry's own command never runs: it always ends as "back to
 * the menu".
 */
UCLASS(meta = (DisplayName = "Dispatch: mission sheet"))
class TERMINALSDISPATCHBRIDGE_API UTerminalStep_DispatchFile : public UTerminalStep
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FGuid OfferId;

	virtual void Begin_Implementation(UTerminalSession* Session) override;
	virtual ETerminalStepState Tick_Implementation(UTerminalSession* Session, float DeltaSeconds) override;
	virtual ETerminalStepState HandleKey_Implementation(UTerminalSession* Session, ETerminalKey Key, const FString& Char) override;
	virtual TArray<FTerminalLine> BuildLines_Implementation(const UTerminalSession* Session) const override;
	virtual FText GetFooter_Implementation() const override;

private:
	enum class EPane : uint8 { Team, Gear, Result };
	enum class ERow : uint8 { Agent, Send, Myself, Worn, Store };

	struct FSheetRow
	{
		ERow Kind = ERow::Agent;
		FName Agent;
		/** Worn: loadout index. Store: stockpile index. */
		int32 Index = INDEX_NONE;
	};

	TArray<FSheetRow> GetRows(const UDispatchSubsystem& Dispatch, const FDispatchMissionOffer& Offer) const;
	void Activate(UDispatchSubsystem& Dispatch, const FDispatchMissionOffer& Offer, const FSheetRow& Row);
	void ToggleAgent(const UDispatchSubsystem& Dispatch, const FDispatchMissionOffer& Offer, FName Agent);
	void Send(UDispatchSubsystem& Dispatch);
	void GoMyself(UDispatchSubsystem& Dispatch);
	void ShowResult(const FText& Text, bool bGood);
	/** Unticks whoever cannot go any more. */
	void DropUnavailable(const UDispatchSubsystem& Dispatch);

	void BuildTeam(const UTerminalSession& Session, const UDispatchSubsystem& Dispatch, const FDispatchMissionOffer& Offer, TArray<FTerminalLine>& Out) const;
	void BuildGear(const UTerminalSession& Session, const UDispatchSubsystem& Dispatch, const FDispatchMissionOffer& Offer, TArray<FTerminalLine>& Out) const;

	EPane Pane = EPane::Team;
	TArray<FName> Team;
	int32 Cursor = 0;
	/** Cursor of the team pane while the gear pane is open. */
	int32 TeamCursor = 0;
	FName GearAgent;
	FText Notice;
	FText ResultText;
	bool bResultGood = true;
};
