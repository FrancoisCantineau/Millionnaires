// Console commands to test the Dispatch without its control room UI.
//   dispatch.status                    crew, stores, offers, missions
//   dispatch.offer Resource.Food       "we need food": offer for the most logical zone
//   dispatch.send [count]              sends the first offer with the first available crew
//   dispatch.recall                    calls the first running mission back
//   dispatch.skip 120                  moves dispatch time forward (seconds)
//   dispatch.day                       jumps to the next day (upkeep, healing)
//   dispatch.stock Resource.Food 5     adds (or removes with a negative amount) to the stores
//   dispatch.heal / dispatch.newrun / dispatch.pause / dispatch.resume

#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchSettings.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "DispatchModule.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameplayTagsManager.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace DispatchDebug
{
	static UDispatchSubsystem* Get(UWorld* World)
	{
		return World ? UDispatchSubsystem::Get(World) : nullptr;
	}

	static void Print(const FString& Message, const FColor Color = FColor::Cyan)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 8.f, Color, Message);
		}
		UE_LOG(LogDispatch, Log, TEXT("[Dispatch] %s"), *Message);
	}

	static FGameplayTag ParseTag(const FString& Text)
	{
		return UGameplayTagsManager::Get().RequestGameplayTag(FName(*Text), /*ErrorIfNotFound*/ false);
	}

	static FString AgentLine(const UDispatchSubsystem& Dispatch, const FDispatchAgentState& Agent)
	{
		return FString::Printf(TEXT("  %s [%s] health %.0f%% stress %.0f%% fatigue %.0f%% gear %d"),
			*Dispatch.GetAgentDisplayName(Agent.AgentId).ToString(),
			*UEnum::GetDisplayValueAsText(Agent.Status).ToString(),
			Agent.Health01 * 100.f, Agent.Stress01 * 100.f, Agent.Fatigue01 * 100.f, Agent.Loadout.Num());
	}
}

static FAutoConsoleCommandWithWorldAndArgs GDispatchStatusCmd(
	TEXT("dispatch.status"),
	TEXT("dispatch.status: crew, stores, offers and missions of the Dispatch."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const UDispatchSubsystem* Dispatch = DispatchDebug::Get(World);
		if (!Dispatch)
		{
			DispatchDebug::Print(TEXT("No Dispatch subsystem (is the Dispatch plugin enabled?)"), FColor::Red);
			return;
		}
		// Printed bottom-up on screen: build the text first, then print once per line in reverse.
		TArray<FString> Lines;
		Lines.Add(FString::Printf(TEXT("Day %d, %.0f s%s"), Dispatch->GetDay(), Dispatch->GetElapsedSeconds(), Dispatch->IsPaused() ? TEXT(" (paused)") : TEXT("")));

		Lines.Add(TEXT("Crew:"));
		for (const FDispatchAgentState& Agent : Dispatch->GetCrew())
		{
			Lines.Add(DispatchDebug::AgentLine(*Dispatch, Agent));
		}

		Lines.Add(TEXT("Stores:"));
		for (const TPair<FGameplayTag, float>& Pair : Dispatch->GetStockpile())
		{
			const float Days = Dispatch->GetDaysOfSupply(Pair.Key);
			Lines.Add(Days >= 0.f
				? FString::Printf(TEXT("  %s: %.1f (%.1f days)"), *Pair.Key.ToString(), Pair.Value, Days)
				: FString::Printf(TEXT("  %s: %.1f"), *Pair.Key.ToString(), Pair.Value));
		}
		for (const FDispatchStockpileItem& Item : Dispatch->GetStockpileItems())
		{
			Lines.Add(FString::Printf(TEXT("  %s x%d (%.0f%%)"), *Item.Item.GetAssetName(), Item.Count, Item.Condition01 * 100.f));
		}

		Lines.Add(TEXT("Offers:"));
		for (const FDispatchMissionOffer& Offer : Dispatch->GetOffers())
		{
			Lines.Add(FString::Printf(TEXT("  %s -> %s (%s) %.0f s left"), *GetNameSafe(Offer.definition), *Offer.target.Zone.ToString(),
				*Offer.target.Resource.ToString(), Offer.timeRemainingSec));
		}

		Lines.Add(TEXT("Missions:"));
		for (const FDispatchActiveMission& Mission : Dispatch->GetActiveMissions())
		{
			Lines.Add(FString::Printf(TEXT("  %s [%s %.0f%%] -> %s, %d/%d out, chance %.0f%%"), *GetNameSafe(Mission.definition),
				*UEnum::GetDisplayValueAsText(Mission.state).ToString(), Mission.stageProgress01 * 100.f, *Mission.target.Zone.ToString(),
				Mission.activeAgentIds.Num(), Mission.agentIds.Num(), Mission.successChance01 * 100.f));
		}

		for (int32 i = Lines.Num() - 1; i >= 0; --i)
		{
			DispatchDebug::Print(Lines[i]);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GDispatchOfferCmd(
	TEXT("dispatch.offer"),
	TEXT("dispatch.offer <Resource tag>: asks for a mission bringing this resource back (e.g. Resource.Food)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UDispatchSubsystem* Dispatch = DispatchDebug::Get(World);
		if (!Dispatch || Args.Num() < 1)
		{
			DispatchDebug::Print(TEXT("Usage: dispatch.offer Resource.Food"));
			return;
		}
		const FGameplayTag Resource = DispatchDebug::ParseTag(Args[0]);
		FText Reason;
		const FGuid Id = Dispatch->RequestMissionForResource(Resource, Reason);
		DispatchDebug::Print(Id.IsValid() ? FString::Printf(TEXT("Offer %s created."), *Id.ToString()) : FString::Printf(TEXT("No offer: %s"), *Reason.ToString()),
			Id.IsValid() ? FColor::Green : FColor::Orange);
	}));

static FAutoConsoleCommandWithWorldAndArgs GDispatchSendCmd(
	TEXT("dispatch.send"),
	TEXT("dispatch.send [count]: sends the oldest offer with the first available crew members (default: the mission minimum)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UDispatchSubsystem* Dispatch = DispatchDebug::Get(World);
		if (!Dispatch)
		{
			return;
		}
		const TArray<FDispatchMissionOffer> Offers = Dispatch->GetOffers();
		if (Offers.Num() == 0)
		{
			DispatchDebug::Print(TEXT("No offer. Try dispatch.offer Resource.Food"), FColor::Orange);
			return;
		}
		const FDispatchMissionOffer& Offer = Offers[0];
		int32 Count = (Offer.definition ? FMath::Max(1, Offer.definition->successModel.minAgents) : 1);
		if (Args.Num() > 0)
		{
			Count = FMath::Max(1, FCString::Atoi(*Args[0]));
		}
		TArray<FName> Team = Dispatch->GetAvailableAgents();
		if (Team.Num() > Count)
		{
			Team.SetNum(Count);
		}
		FText Reason;
		if (!Dispatch->CanAcceptOffer(Offer.offerId, Team, Reason))
		{
			DispatchDebug::Print(FString::Printf(TEXT("Cannot send: %s"), *Reason.ToString()), FColor::Orange);
			return;
		}
		const FGuid MissionId = Dispatch->AcceptOffer(Offer.offerId, Team);
		DispatchDebug::Print(FString::Printf(TEXT("Mission %s: %d crew sent to %s."), *MissionId.ToString(), Team.Num(), *Offer.target.Zone.ToString()), FColor::Green);
	}));

static FAutoConsoleCommandWithWorldAndArgs GDispatchRecallCmd(
	TEXT("dispatch.recall"),
	TEXT("dispatch.recall: calls the first running mission back by radio."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UDispatchSubsystem* Dispatch = DispatchDebug::Get(World);
		if (!Dispatch)
		{
			return;
		}
		for (const FDispatchActiveMission& Mission : Dispatch->GetActiveMissions())
		{
			if (Dispatch->RecallMission(Mission.missionId))
			{
				DispatchDebug::Print(FString::Printf(TEXT("Mission %s recalled."), *Mission.missionId.ToString()));
				return;
			}
		}
		DispatchDebug::Print(TEXT("Nothing to recall."), FColor::Orange);
	}));

static FAutoConsoleCommandWithWorldAndArgs GDispatchSkipCmd(
	TEXT("dispatch.skip"),
	TEXT("dispatch.skip <seconds>: moves dispatch time forward (missions, offers, healing)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UDispatchSubsystem* Dispatch = DispatchDebug::Get(World);
		if (!Dispatch)
		{
			return;
		}
		const float Seconds = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 30.f;
		Dispatch->AdvanceTime(Seconds);
		DispatchDebug::Print(FString::Printf(TEXT("Dispatch time +%.0f s (day %d)."), Seconds, Dispatch->GetDay()));
	}));

static FAutoConsoleCommandWithWorldAndArgs GDispatchDayCmd(
	TEXT("dispatch.day"),
	TEXT("dispatch.day: jumps to the start of the next dispatch day (food eaten, wounds heal)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UDispatchSubsystem* Dispatch = DispatchDebug::Get(World);
		if (!Dispatch)
		{
			return;
		}
		const double DayLength = FMath::Max(60.0, static_cast<double>(GetDefault<UDispatchSettings>()->SecondsPerDay));
		const double Into = FMath::Fmod(Dispatch->GetElapsedSeconds(), DayLength);
		Dispatch->AdvanceTime(static_cast<float>(DayLength - Into) + 0.01f);
		DispatchDebug::Print(FString::Printf(TEXT("Day %d."), Dispatch->GetDay()));
	}));

static FAutoConsoleCommandWithWorldAndArgs GDispatchStockCmd(
	TEXT("dispatch.stock"),
	TEXT("dispatch.stock <Resource tag> <amount>: adds to the control room stores (negative removes)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UDispatchSubsystem* Dispatch = DispatchDebug::Get(World);
		if (!Dispatch || Args.Num() < 2)
		{
			DispatchDebug::Print(TEXT("Usage: dispatch.stock Resource.Food 5"));
			return;
		}
		const FGameplayTag Resource = DispatchDebug::ParseTag(Args[0]);
		const float Amount = FCString::Atof(*Args[1]);
		if (Amount >= 0.f)
		{
			Dispatch->AddToStockpile(Resource, Amount);
		}
		else
		{
			Dispatch->TakeFromStockpile(Resource, -Amount);
		}
		DispatchDebug::Print(FString::Printf(TEXT("%s: %.1f"), *Resource.ToString(), Dispatch->GetStockpileAmount(Resource)));
	}));

static FAutoConsoleCommandWithWorldAndArgs GDispatchHealCmd(
	TEXT("dispatch.heal"),
	TEXT("dispatch.heal: heals and calms the whole crew in the ship."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UDispatchSubsystem* Dispatch = DispatchDebug::Get(World);
		if (!Dispatch)
		{
			return;
		}
		for (const FDispatchAgentState& Agent : Dispatch->GetCrew())
		{
			Dispatch->HealAgent(Agent.AgentId, 1.f);
			Dispatch->AddAgentStress(Agent.AgentId, -1.f);
		}
		DispatchDebug::Print(TEXT("Crew healed."));
	}));

static FAutoConsoleCommandWithWorldAndArgs GDispatchNewRunCmd(
	TEXT("dispatch.newrun"),
	TEXT("dispatch.newrun: restarts the Dispatch from the settings (starting crew and stores)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UDispatchSubsystem* Dispatch = DispatchDebug::Get(World))
		{
			Dispatch->StartNewRun();
			DispatchDebug::Print(TEXT("New Dispatch run."));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GDispatchPauseCmd(
	TEXT("dispatch.pause"),
	TEXT("dispatch.pause: stops dispatch time (debug reason)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UDispatchSubsystem* Dispatch = DispatchDebug::Get(World))
		{
			Dispatch->SetPaused(TEXT("Debug"), true);
			DispatchDebug::Print(TEXT("Dispatch paused."));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GDispatchResumeCmd(
	TEXT("dispatch.resume"),
	TEXT("dispatch.resume: removes the debug pause."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UDispatchSubsystem* Dispatch = DispatchDebug::Get(World))
		{
			Dispatch->SetPaused(TEXT("Debug"), false);
			DispatchDebug::Print(TEXT("Dispatch resumed."));
		}
	}));

#endif // !UE_BUILD_SHIPPING
