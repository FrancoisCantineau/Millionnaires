#include "HydroponicsDispatchBridge.h"

#include "Dispatch/Core/DispatchServices.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "HydroponicsSubsystem.h"
#include "Text/GameTextSettings.h"

#include "Engine/GameInstance.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "HydroponicsDispatchBridge"

namespace HydroponicsDispatchBridgePrivate
{
	/** Seconds between two looks at the farms. */
	constexpr float RefreshInterval = 5.f;
}

void UHydroponicsDispatchBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	Farms = Collection.InitializeDependency<UHydroponicsSubsystem>();
	UDispatchSubsystem* Dispatch = Collection.InitializeDependency<UDispatchSubsystem>();
	Super::Initialize(Collection);

	BoundDispatch = Dispatch;
	if (Dispatch)
	{
		Dispatch->OnMissionFinished.AddDynamic(this, &UHydroponicsDispatchBridge::HandleMissionFinished);
		Dispatch->OnRestored.AddDynamic(this, &UHydroponicsDispatchBridge::HandleDispatchRestored);
	}
	if (GetGameInstance())
	{
		GetGameInstance()->GetTimerManager().SetTimer(RefreshTimer, this, &UHydroponicsDispatchBridge::RefreshOffers,
			HydroponicsDispatchBridgePrivate::RefreshInterval, /*bLoop*/ true);
	}
}

void UHydroponicsDispatchBridge::Deinitialize()
{
	if (GetGameInstance())
	{
		GetGameInstance()->GetTimerManager().ClearTimer(RefreshTimer);
	}
	if (UDispatchSubsystem* Dispatch = BoundDispatch.Get())
	{
		Dispatch->OnMissionFinished.RemoveDynamic(this, &UHydroponicsDispatchBridge::HandleMissionFinished);
		Dispatch->OnRestored.RemoveDynamic(this, &UHydroponicsDispatchBridge::HandleDispatchRestored);
	}
	BoundDispatch.Reset();
	Farms.Reset();
	NextOfferTime.Reset();
	Super::Deinitialize();
}

bool UHydroponicsDispatchBridge::NeedsHands(const FGameplayTag& Zone) const
{
	const UHydroponicsDispatchSettings* Settings = GetDefault<UHydroponicsDispatchSettings>();
	FHydroFarmReport Report;
	return Farms.IsValid() && Farms->GetReport(Zone, Report) && Report.bRunning
		&& (Report.Nutrients01 < Settings->TendBelowNutrients01 || Report.Dead >= Settings->TendFromDeadBeds || Report.Infestation01 >= Settings->TendFromInfestation01);
}

void UHydroponicsDispatchBridge::RefreshOffers()
{
	const UHydroponicsSubsystem* Hydroponics = Farms.Get();
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	if (!Hydroponics || !Dispatch || Dispatch->IsPaused())
	{
		return;
	}
	const UHydroponicsDispatchSettings* Settings = GetDefault<UHydroponicsDispatchSettings>();
	for (const FGameplayTag& Zone : Hydroponics->GetFarmZones())
	{
		UDispatchZoneService* ZoneService = Dispatch->GetZoneService();
		const bool bKnown = ZoneService && ZoneService->IsZoneKnown(Zone);
		RefreshOffer(Settings->RestartMission, Zone, bKnown && Hydroponics->CanStart(Zone));
		// One offer at a time in a zone: food first, it withers. The other one is withdrawn before.
		FHydroFarmReport Report;
		const bool bRipe = Hydroponics->GetReport(Zone, Report) && Report.RipeUnits >= Settings->HarvestFromUnits;
		RefreshOffer(Settings->TendMission, Zone, bKnown && !bRipe && NeedsHands(Zone));
		RefreshOffer(Settings->HarvestMission, Zone, bKnown && bRipe);
	}
}

void UHydroponicsDispatchBridge::RefreshOffer(const TSoftObjectPtr<UDispatchMissionDefinition>& Mission, const FGameplayTag& Zone, bool bNeeded)
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	UDispatchMissionDefinition* Definition = Mission.LoadSynchronous();
	if (!Dispatch || !Definition)
	{
		return;
	}
	const FString Key = Definition->GetName() + TEXT("|") + Zone.ToString();
	bool bHandled = false;
	for (const FDispatchMissionOffer& Offer : Dispatch->GetOffers())
	{
		if (Offer.definition == Definition && Offer.target.Zone == Zone)
		{
			if (!bNeeded)
			{
				Dispatch->DeclineOffer(Offer.offerId);
				return;
			}
			bHandled = true;
		}
	}
	for (const FDispatchActiveMission& Active : Dispatch->GetActiveMissions())
	{
		bHandled |= Active.definition == Definition && Active.target.Zone == Zone && !Active.IsFinished();
	}
	if (!bNeeded && !bHandled)
	{
		return;
	}
	const double* WaitUntil = NextOfferTime.Find(Key);
	if (!bHandled && (!WaitUntil || Dispatch->GetElapsedSeconds() >= *WaitUntil))
	{
		// Refused when the zone already has a team: tried again at the next look.
		bHandled = Dispatch->CreateOfferInZone(Definition, Zone).IsValid();
	}
	if (bHandled)
	{
		// The wait starts when the offer or the mission ends.
		NextOfferTime.Add(Key, Dispatch->GetElapsedSeconds() + GetDefault<UHydroponicsDispatchSettings>()->RetrySeconds);
	}
}

void UHydroponicsDispatchBridge::HandleMissionFinished(const FDispatchMissionReport& Report)
{
	UHydroponicsSubsystem* Hydroponics = Farms.Get();
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	if (!Hydroponics || !Dispatch || Report.Outcome != EDispatchMissionOutcome::Success)
	{
		return;
	}
	const UHydroponicsDispatchSettings* Settings = GetDefault<UHydroponicsDispatchSettings>();
	const FGameplayTag Zone = Report.Target.Zone;
	FText Line;
	if (!Settings->RestartMission.IsNull() && Settings->RestartMission.ToSoftObjectPath() == Report.Definition.ToSoftObjectPath())
	{
		FHydroFarmReport Farm;
		Hydroponics->StartFarm(Zone);
		if (Hydroponics->GetReport(Zone, Farm))
		{
			Line = Farm.bRunning ? GameText::Get(TEXT("HydroponicsDispatch.Log.Restarted"), LOCTEXT("Log.Restarted", "{Zone}: pumps and lights are back."))
				: GameText::Get(TEXT("HydroponicsDispatch.Log.NoPower"), LOCTEXT("Log.NoPower", "{Zone}: nothing starts without power."));
		}
	}
	else if (!Settings->TendMission.IsNull() && Settings->TendMission.ToSoftObjectPath() == Report.Definition.ToSoftObjectPath())
	{
		const float Carried = Settings->CompostResource.IsValid() ? Dispatch->TakeFromStockpile(Settings->CompostResource, Settings->CompostPerMission) : 0.f;
		const float Brought = Carried + Settings->CompostOnSite;
		const float Used = Hydroponics->Tend(Zone, Brought);
		// What the tank had no room for comes back.
		const float Left = FMath::Min(Carried, Brought - Used);
		if (Left > 0.05f)
		{
			Dispatch->AddToStockpile(Settings->CompostResource, Left);
		}
		Line = GameText::Get(TEXT("HydroponicsDispatch.Log.Tended"), LOCTEXT("Log.Tended", "{Zone}: beds cleared, crops fed."));
	}
	if (!Line.IsEmpty())
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Zone"), Report.Target.ZoneName);
		Dispatch->AddLog(Report.MissionId, NAME_None, FText::Format(Line, Args), DispatchTags::Log_System);
	}
}

void UHydroponicsDispatchBridge::HandleDispatchRestored()
{
	NextOfferTime.Reset(); // the Dispatch time restarted
}

#undef LOCTEXT_NAMESPACE
