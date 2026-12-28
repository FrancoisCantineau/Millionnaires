#pragma once

#include "CoreMinimal.h"
#include "TerminalCommandHandler.h"
#include "TerminalDispatchHandler.generated.h"

class UDispatchSubsystem;

/** Terminal.Command.Dispatch.*: offers, teams, crew and stores, as text on a terminal. */
UCLASS()
class TERMINALSDISPATCHBRIDGE_API UTerminalDispatchHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalDispatchHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;
	virtual TArray<FTerminalEntry> GetListEntries_Implementation(const FTerminalCommandContext& Context) const override;

private:
	struct FTeamPick
	{
		TArray<FName> Agents;
		float Chance01 = 0.f;
		double PickedAt = 0.0;
	};

	/** Best team available for an offer: adds crew members while they really help. Kept one second. */
	FTeamPick PickTeam(const UDispatchSubsystem& Dispatch, const struct FDispatchMissionOffer& Offer) const;

	void ListOffers(const UDispatchSubsystem& Dispatch, TArray<FTerminalEntry>& Out) const;
	void ListTeams(const UDispatchSubsystem& Dispatch, TArray<FTerminalEntry>& Out) const;
	void ListResources(const UDispatchSubsystem& Dispatch, TArray<FTerminalEntry>& Out) const;

	FTerminalCommandResult Send(UDispatchSubsystem& Dispatch, const FTerminalCommand& Command) const;
	FTerminalCommandResult ReportCrew(const UDispatchSubsystem& Dispatch) const;
	FTerminalCommandResult ReportStores(const UDispatchSubsystem& Dispatch) const;

	mutable TMap<FGuid, FTeamPick> Picks;
};
