#include "CreatureNestsDispatchBridge.h"

#include "CreatureNestSubsystem.h"
#include "CreatureNestsTags.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "Text/GameTextSettings.h"

#include "Engine/GameInstance.h"
#include "HAL/PlatformTime.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "CreatureNestsDispatchBridge"

namespace CreatureNestsDispatchBridgePrivate
{
	bool IsOut(EDispatchMissionState State)
	{
		return State == EDispatchMissionState::Accepted || State == EDispatchMissionState::Traveling
			|| State == EDispatchMissionState::Working || State == EDispatchMissionState::Returning;
	}

	/** Seconds during which the same line about the same zone is not written again. */
	constexpr double LogCooldownSeconds = 8.0;

	/** Seconds between two checks of the purges to offer again. */
	constexpr float RefreshInterval = 5.f;
}

void UCreatureNestsDispatchBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UCreatureNestSubsystem* Nests = Collection.InitializeDependency<UCreatureNestSubsystem>();
	UDispatchSubsystem* Dispatch = Collection.InitializeDependency<UDispatchSubsystem>();
	Super::Initialize(Collection);

	BoundNests = Nests;
	BoundDispatch = Dispatch;
	if (Nests)
	{
		NestHandle = Nests->OnNestChangedNative.AddUObject(this, &UCreatureNestsDispatchBridge::HandleNestChanged);
		RestoredHandle = Nests->OnNestsRestoredNative.AddUObject(this, &UCreatureNestsDispatchBridge::RefreshPurgeOffers);
	}
	if (Dispatch)
	{
		Dispatch->OnMissionFinished.AddDynamic(this, &UCreatureNestsDispatchBridge::HandleMissionFinished);
		Dispatch->OnRestored.AddDynamic(this, &UCreatureNestsDispatchBridge::HandleDispatchRestored);
	}
	if (Nests && Dispatch && GetGameInstance())
	{
		GetGameInstance()->GetTimerManager().SetTimer(RefreshTimer, this, &UCreatureNestsDispatchBridge::RefreshPurgeOffers,
			CreatureNestsDispatchBridgePrivate::RefreshInterval, /*bLoop*/ true);
	}
}

void UCreatureNestsDispatchBridge::Deinitialize()
{
	if (GetGameInstance())
	{
		GetGameInstance()->GetTimerManager().ClearTimer(RefreshTimer);
	}
	if (UCreatureNestSubsystem* Nests = BoundNests.Get())
	{
		Nests->OnNestChangedNative.Remove(NestHandle);
		Nests->OnNestsRestoredNative.Remove(RestoredHandle);
	}
	if (UDispatchSubsystem* Dispatch = BoundDispatch.Get())
	{
		Dispatch->OnMissionFinished.RemoveDynamic(this, &UCreatureNestsDispatchBridge::HandleMissionFinished);
		Dispatch->OnRestored.RemoveDynamic(this, &UCreatureNestsDispatchBridge::HandleDispatchRestored);
	}
	BoundNests.Reset();
	BoundDispatch.Reset();
	LastLogTime.Reset();
	Super::Deinitialize();
}

bool UCreatureNestsDispatchBridge::ZonesOverlap(const FGameplayTag& A, const FGameplayTag& B)
{
	return A.IsValid() && B.IsValid() && (A.MatchesTag(B) || B.MatchesTag(A));
}

bool UCreatureNestsDispatchBridge::IsPurge(const TSoftObjectPtr<UDispatchMissionDefinition>& Definition) const
{
	return !PurgeMission.IsNull() && PurgeMission.ToSoftObjectPath() == Definition.ToSoftObjectPath();
}

void UCreatureNestsDispatchBridge::HandleNestChanged(const FCreatureNestState& Nest, const FGameplayTag& EventTag)
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	if (!Dispatch)
	{
		return;
	}
	const bool bFromSpread = EventTag == CreatureNestsTags::Event_Nest_Seeded && Nest.Generation > 0;
	if (EventTag == CreatureNestsTags::Event_Nest_Grew || bFromSpread)
	{
		HitTeamsOut(*Dispatch, Nest);
	}
	if (bLogNests)
	{
		if (EventTag == CreatureNestsTags::Event_Nest_Discovered)
		{
			LogZone(TEXT("CreatureNestsDispatch.Log.Discovered"), LOCTEXT("Log.Discovered", "Nest found: {Zone}."), Nest.Zone);
		}
		else if (EventTag == CreatureNestsTags::Event_Nest_Destroyed && Nest.bKnown)
		{
			LogZone(TEXT("CreatureNestsDispatch.Log.Destroyed"), LOCTEXT("Log.Destroyed", "Nest destroyed: {Zone}."), Nest.Zone);
		}
		else if (bFromSpread && Nest.bKnown)
		{
			LogZone(TEXT("CreatureNestsDispatch.Log.Spread"), LOCTEXT("Log.Spread", "The infestation spreads: {Zone}."), Nest.Zone);
		}
	}
	// Offers follow known pressure (discovered, grew, destroyed...).
	if (EventTag != CreatureNestsTags::Event_Nest_Damaged && EventTag != CreatureNestsTags::Event_Nest_CreatureSpawned)
	{
		RefreshPurgeOffers();
	}
}

void UCreatureNestsDispatchBridge::HitTeamsOut(UDispatchSubsystem& Dispatch, const FCreatureNestState& Nest)
{
	const float Pressure = Nest.Definition ? Nest.Definition->GetPressure(Nest.Stage) : 0.f;
	if (Pressure <= 0.f)
	{
		return;
	}
	TArray<FText> Lines = GameText::GetAll(TEXT("CreatureNestsDispatch.Radio.Grew."));
	if (Lines.Num() == 0)
	{
		Lines.Add(LOCTEXT("Radio.Grew", "{Agent} here... something is growing on the walls in {Zone}. It moves."));
	}
	const UCreatureNestSubsystem* Nests = BoundNests.Get();
	for (const FDispatchActiveMission& Mission : Dispatch.GetActiveMissions())
	{
		if (!CreatureNestsDispatchBridgePrivate::IsOut(Mission.state) || !ZonesOverlap(Mission.target.Zone, Nest.Zone))
		{
			continue;
		}
		Dispatch.AddMissionSuccessModifier(Mission.missionId, -SuccessPenaltyPerPressure * Pressure);
		for (const FName& AgentId : Mission.activeAgentIds)
		{
			Dispatch.AddAgentStress(AgentId, StressPerPressure * Pressure);
		}
		const FName Speaker = Mission.activeAgentIds.Num() > 0 ? Mission.activeAgentIds[FMath::RandHelper(Mission.activeAgentIds.Num())] : NAME_None;
		FFormatNamedArguments Args;
		Args.Add(TEXT("Agent"), Speaker.IsNone() ? FText::GetEmpty() : Dispatch.GetAgentDisplayName(Speaker));
		Args.Add(TEXT("Zone"), Mission.target.ZoneName.IsEmpty() && Nests ? Nests->GetZoneDisplayName(Nest.Zone) : Mission.target.ZoneName);
		Args.Add(TEXT("Count"), FText::AsNumber(1));
		Dispatch.AddLog(Mission.missionId, Speaker, FText::Format(Lines[FMath::RandHelper(Lines.Num())], Args), DispatchTags::Log_Radio);
	}
	// The team saw it: it is known now.
	if (bTeamsReportNests && !Nest.bKnown)
	{
		for (const FDispatchActiveMission& Mission : Dispatch.GetActiveMissions())
		{
			if (CreatureNestsDispatchBridgePrivate::IsOut(Mission.state) && ZonesOverlap(Mission.target.Zone, Nest.Zone))
			{
				if (UCreatureNestSubsystem* MutableNests = BoundNests.Get())
				{
					MutableNests->MarkNestKnown(Nest.Id);
				}
				break;
			}
		}
	}
}

void UCreatureNestsDispatchBridge::HandleMissionFinished(const FDispatchMissionReport& Report)
{
	UCreatureNestSubsystem* Nests = BoundNests.Get();
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	const FGameplayTag Zone = Report.Target.Zone;
	if (!Nests || !Dispatch || !Zone.IsValid())
	{
		return;
	}

	if (IsPurge(Report.Definition) && Report.Outcome == EDispatchMissionOutcome::Success)
	{
		const int32 Killed = Nests->DamageNestsInZone(Zone, PurgeDamage, CreatureNestsTags::Damage_Purge, PurgeMaxNests);
		LogZone(TEXT("CreatureNestsDispatch.Log.Purged"), LOCTEXT("Log.Purged", "Purge done in {Zone}: {Count} nest(s) burnt."), Zone, Killed);
		RefreshPurgeOffers();
		return;
	}

	if (!bTeamsReportNests)
	{
		return;
	}
	const int32 Found = Nests->MarkZoneNestsKnown(Zone);
	if (Found <= 0)
	{
		return;
	}
	TArray<FText> Lines = GameText::GetAll(TEXT("CreatureNestsDispatch.Radio.Report."));
	if (Lines.Num() == 0)
	{
		Lines.Add(LOCTEXT("Radio.Report", "{Agent}: before I forget... {Count} nest(s) in {Zone}. Big ones."));
	}
	const FName Speaker = Report.AgentIds.Num() > 0 ? Report.AgentIds[0] : NAME_None;
	FFormatNamedArguments Args;
	Args.Add(TEXT("Agent"), Speaker.IsNone() ? FText::GetEmpty() : Dispatch->GetAgentDisplayName(Speaker));
	Args.Add(TEXT("Zone"), Report.Target.ZoneName.IsEmpty() ? Nests->GetZoneDisplayName(Zone) : Report.Target.ZoneName);
	Args.Add(TEXT("Count"), FText::AsNumber(Found));
	Dispatch->AddLog(Report.MissionId, Speaker, FText::Format(Lines[FMath::RandHelper(Lines.Num())], Args), DispatchTags::Log_Report);
}

void UCreatureNestsDispatchBridge::HandleDispatchRestored()
{
	NextOfferTime.Reset(); // the Dispatch time restarted
	RefreshPurgeOffers();
}

void UCreatureNestsDispatchBridge::RefreshPurgeOffers()
{
	UCreatureNestSubsystem* Nests = BoundNests.Get();
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	if (!Nests || !Dispatch || PurgeMission.IsNull() || bRefreshing || Dispatch->IsPaused())
	{
		return;
	}
	TGuardValue<bool> Guard(bRefreshing, true);
	UDispatchMissionDefinition* Definition = PurgeMission.LoadSynchronous();
	if (!Definition)
	{
		return;
	}
	const TMap<FGameplayTag, float> Known = Nests->GetInfestedZones(/*bKnownOnly*/ true);

	// Withdraw offers of zones that are clean (or no longer known as infested).
	for (const FDispatchMissionOffer& Offer : Dispatch->GetOffers())
	{
		if (Offer.definition == Definition && Nests->GetZonePressure(Offer.target.Zone, true, true) <= 0.f)
		{
			Dispatch->DeclineOffer(Offer.offerId);
		}
	}

	for (const TPair<FGameplayTag, float>& Pair : Known)
	{
		if (Pair.Value < PurgeOfferPressure)
		{
			continue;
		}
		bool bHandled = false;
		for (const FDispatchMissionOffer& Offer : Dispatch->GetOffers())
		{
			bHandled |= Offer.definition == Definition && ZonesOverlap(Offer.target.Zone, Pair.Key);
		}
		for (const FDispatchActiveMission& Mission : Dispatch->GetActiveMissions())
		{
			bHandled |= Mission.definition == Definition && !Mission.IsFinished() && ZonesOverlap(Mission.target.Zone, Pair.Key);
		}
		if (!bHandled)
		{
			const double* WaitUntil = NextOfferTime.Find(Pair.Key);
			if (WaitUntil && Dispatch->GetElapsedSeconds() < *WaitUntil)
			{
				continue;
			}
			bHandled = Dispatch->CreateOfferInZone(Definition, Pair.Key).IsValid();
		}
		if (bHandled)
		{
			// The wait starts when the offer or the mission ends.
			NextOfferTime.Add(Pair.Key, Dispatch->GetElapsedSeconds() + PurgeRetrySeconds);
		}
	}
}

void UCreatureNestsDispatchBridge::LogZone(const TCHAR* Key, const FText& Default, const FGameplayTag& Zone, int32 Count)
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	const UCreatureNestSubsystem* Nests = BoundNests.Get();
	if (!Dispatch || !Nests)
	{
		return;
	}
	const FString ThrottleKey = FString(Key) + TEXT("|") + Zone.ToString();
	const double Now = FPlatformTime::Seconds();
	if (const double* Last = LastLogTime.Find(ThrottleKey); Last && Now - *Last < CreatureNestsDispatchBridgePrivate::LogCooldownSeconds)
	{
		return;
	}
	LastLogTime.Add(ThrottleKey, Now);
	FFormatNamedArguments Args;
	Args.Add(TEXT("Zone"), Nests->GetZoneDisplayName(Zone));
	Args.Add(TEXT("Count"), FText::AsNumber(Count));
	Dispatch->AddLog(FGuid(), NAME_None, FText::Format(GameText::Get(FName(Key), Default), Args), DispatchTags::Log_Alert);
}

#undef LOCTEXT_NAMESPACE
