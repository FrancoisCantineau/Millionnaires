// UDispatchSubsystem: what the player does in person (takes an offer, hands supplies over, finishes a team's work).
#include "Dispatch/Core/DispatchSubsystem.h"
#include "DispatchSubsystemPrivate.h"

#include "Core/GameplayEventContext.h"
#include "Dispatch/Core/DispatchServices.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Actor.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "Dispatch"

void UDispatchSubsystem::SetPlayerService(UDispatchPlayerService* Service)
{
	PlayerService = Service ? Service : NewObject<UDispatchPlayerService>(this);
	PlayerService->Dispatch = this;
}

bool UDispatchSubsystem::CanPlayerTakeOffer(const FGuid& OfferId, FText& OutReason) const
{
	OutReason = FText::GetEmpty();
	FDispatchMissionOffer Offer;
	return PlayerService && TryGetOffer(OfferId, Offer) && Offer.definition && PlayerService->CanTakeOffer(Offer, OutReason);
}

bool UDispatchSubsystem::PlayerTakeOffer(const FGuid& OfferId, FText& OutMessage)
{
	if (!CanPlayerTakeOffer(OfferId, OutMessage))
	{
		return false;
	}
	FDispatchMissionOffer Offer;
	TryGetOffer(OfferId, Offer);
	return PlayerService->TakeOffer(Offer, OutMessage);
}

TArray<FDispatchHaulEntry> UDispatchSubsystem::DepositFromPlayer(AActor* Player, const TSoftObjectPtr<UObject>& Item)
{
	TArray<FDispatchHaulEntry> Moved;
	if (!Player || !LoadoutService)
	{
		return Moved;
	}
	TArray<FDispatchHaulEntry> Carried;
	LoadoutService->GetPlayerItems(Player, Carried);
	for (const FDispatchHaulEntry& Line : Carried)
	{
		if (Item.IsNull() ? !Line.IsResource() : Line.Item != Item)
		{
			continue;
		}
		FDispatchHaulEntry Deposited;
		if (LoadoutService->DepositPlayerItem(Player, Line.Item, Deposited))
		{
			Moved.Add(Deposited);
		}
	}

	const UGameInstance* GameInstance = GetGameInstance();
	UGameplayEventBus* Bus = GameInstance ? GameInstance->GetSubsystem<UGameplayEventBus>() : nullptr;
	for (const FDispatchHaulEntry& Line : Moved)
	{
		if (!Line.IsResource())
		{
			continue;
		}
		OnPlayerDeposited.Broadcast(Line.Resource, Line.Amount);
		if (Bus)
		{
			FEventContext Context;
			Context.EventTag = DispatchTags::Event_Dispatch_Supply_Deposited;
			Context.Sender = Player;
			Context.Instigator = Player;
			Context.Location = Player->GetActorLocation();
			Context.Magnitude = Line.Amount;
			Context.AdditionalTags.AddTag(Line.Resource);
			if (const UWorld* World = Player->GetWorld())
			{
				Context.WorldTimeSeconds = World->GetTimeSeconds();
			}
			Bus->Broadcast(Context.EventTag, Context);
		}
	}
	return Moved;
}

bool UDispatchSubsystem::FinishWorkEarly(const FGuid& MissionId)
{
	FDispatchActiveMission* Mission = FindMissionMutable(MissionId);
	if (!Mission || Mission->IsFinished() || Mission->outcome != EDispatchMissionOutcome::None)
	{
		return false;
	}
	Mission->outcome = EDispatchMissionOutcome::Success;
	TurnBack(MissionId, /*bByRecall*/ false);
	return true;
}

bool UDispatchSubsystem::IsScoutingKnownPlace(const UDispatchMissionDefinition* Definition) const
{
	return Definition && Definition->missionType.MatchesTag(DispatchTags::Mission_Explore) && Definition->targetZone.IsValid()
		&& ZoneService && ZoneService->IsZoneKnown(Definition->targetZone);
}

FGuid UDispatchSubsystem::RequestExploration(FText& OutReason)
{
	OutReason = FText::GetEmpty();
	for (const FDispatchMissionOffer& Offer : Offers)
	{
		if (Offer.definition && Offer.definition->missionType.MatchesTag(DispatchTags::Mission_Explore))
		{
			return Offer.offerId;
		}
	}

	// The nearest unknown place first: the crew goes a little farther each time.
	FDispatchMissionOffer Best;
	for (const TObjectPtr<UDispatchMissionDefinition>& DefPtr : Definitions)
	{
		UDispatchMissionDefinition* Def = DefPtr.Get();
		if (!Def || !Def->missionType.MatchesTag(DispatchTags::Mission_Explore) || Def->minDay > Day || IsScoutingKnownPlace(Def)
			|| (!Def->bRepeatable && CompletedOnce.Contains(TSoftObjectPtr<UDispatchMissionDefinition>(Def))))
		{
			continue;
		}
		++OfferCounter;
		FRandomStream Rng = MakeRng(OfferCounter * 389);
		FDispatchMissionOffer Offer;
		if (BuildOffer(Def, Rng.RandHelper(MAX_int32), /*bRequestedByPlayer*/ true, Offer)
			&& (!Best.definition || Offer.target.TravelCost < Best.target.TravelCost))
		{
			Best = Offer;
		}
	}
	if (!Best.definition)
	{
		OutReason = GameText::Get(TEXT("Dispatch.Why.NothingToScout"), LOCTEXT("NothingToScout", "Nowhere new to scout right now."));
		return FGuid();
	}
	AddOffer(Best);
	return Best.offerId;
}

#undef LOCTEXT_NAMESPACE
