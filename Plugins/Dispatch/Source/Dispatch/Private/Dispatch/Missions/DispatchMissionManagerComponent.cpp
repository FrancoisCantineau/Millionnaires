/*
 * Millionnaires Project, 2025
 * Created by: "0nnen"
 * Class: "DispatchMissionManagerComponent" - Source
 * Notes: Control room view of the Dispatch: forwards to UDispatchSubsystem and drives the map sites.
 */
#include "Dispatch/Missions/DispatchMissionManagerComponent.h"

#include "Dispatch/Agents/DispatchAgentComponent.h"
#include "Dispatch/Core/DispatchSettings.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Map/DispatchMissionSiteActor.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "DispatchModule.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

#pragma region LIFECYCLE

UDispatchMissionManagerComponent::UDispatchMissionManagerComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

UDispatchSubsystem* UDispatchMissionManagerComponent::GetDispatch() const
{
    return dispatch.IsValid() ? dispatch.Get() : UDispatchSubsystem::Get(this);
}

void UDispatchMissionManagerComponent::BeginPlay()
{
    Super::BeginPlay();

    UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this);
    dispatch = Dispatch;
    if (!Dispatch)
    {
        UE_LOG(LogDispatch, Warning, TEXT("[DispatchMissions] No Dispatch subsystem: the control room shows nothing."));
        return;
    }

    // Project Settings > Dispatch is the source of truth; this component's list is the legacy
    // way, used only when the settings list no mission (old test levels keep working).
    if (bConfigureDispatch && GetDefault<UDispatchSettings>()->MissionDefinitions.Num() == 0)
    {
        TArray<UDispatchMissionDefinition*> Defs;
        for (const TObjectPtr<UDispatchMissionDefinition>& Def : availableDefinitions)
        {
            Defs.Add(Def.Get());
        }
        Dispatch->AddMissionDefinitions(Defs);
        Dispatch->SetOfferSpawning(bAutoSpawnOffers, offerIntervalRangeSec);
    }

    Dispatch->OnOfferAdded.AddDynamic(this, &UDispatchMissionManagerComponent::HandleOfferAdded);
    Dispatch->OnOfferRemoved.AddDynamic(this, &UDispatchMissionManagerComponent::HandleOfferRemoved);
    Dispatch->OnOfferExpired.AddDynamic(this, &UDispatchMissionManagerComponent::HandleOfferExpired);
    Dispatch->OnOfferAccepted.AddDynamic(this, &UDispatchMissionManagerComponent::HandleOfferAccepted);
    Dispatch->OnMissionStateChanged.AddDynamic(this, &UDispatchMissionManagerComponent::HandleMissionStateChanged);
    Dispatch->OnMissionProgress.AddDynamic(this, &UDispatchMissionManagerComponent::HandleMissionProgress);
    Dispatch->OnPausedChanged.AddDynamic(this, &UDispatchMissionManagerComponent::HandlePausedChanged);
    Dispatch->OnRestored.AddDynamic(this, &UDispatchMissionManagerComponent::HandleRestored);

    // Offers and missions that already exist (the Dispatch kept running while the level was away).
    HandleRestored();
}

void UDispatchMissionManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UDispatchSubsystem* Dispatch = dispatch.Get())
    {
        Dispatch->OnOfferAdded.RemoveAll(this);
        Dispatch->OnOfferRemoved.RemoveAll(this);
        Dispatch->OnOfferExpired.RemoveAll(this);
        Dispatch->OnOfferAccepted.RemoveAll(this);
        Dispatch->OnMissionStateChanged.RemoveAll(this);
        Dispatch->OnMissionProgress.RemoveAll(this);
        Dispatch->OnPausedChanged.RemoveAll(this);
        Dispatch->OnRestored.RemoveAll(this);
        // The Dispatch survives the level: never leave it paused by a UI that is gone.
        Dispatch->SetPaused(TEXT("DispatchUI"), false);
    }
    siteByOffer.Reset();
    siteByMission.Reset();
    Super::EndPlay(EndPlayReason);
}

#pragma endregion LIFECYCLE

#pragma region API_RUN

void UDispatchMissionManagerComponent::StartNewRun()
{
    if (UDispatchSubsystem* Dispatch = GetDispatch())
    {
        Dispatch->StartNewRun();
    }
}

void UDispatchMissionManagerComponent::AdvanceDay()
{
    if (UDispatchSubsystem* Dispatch = GetDispatch())
    {
        const float DayLength = FMath::Max(60.f, GetDefault<UDispatchSettings>()->SecondsPerDay);
        const double Into = FMath::Fmod(Dispatch->GetElapsedSeconds(), static_cast<double>(DayLength));
        Dispatch->AdvanceTime(static_cast<float>(DayLength - Into) + 0.01f);
    }
}

int32 UDispatchMissionManagerComponent::GetCurrentDay() const
{
    const UDispatchSubsystem* Dispatch = GetDispatch();
    return Dispatch ? Dispatch->GetDay() : 1;
}

#pragma endregion API_RUN

#pragma region API_TIME

void UDispatchMissionManagerComponent::SetMissionTimePaused(bool bPaused)
{
    if (UDispatchSubsystem* Dispatch = GetDispatch())
    {
        Dispatch->SetPaused(TEXT("DispatchUI"), bPaused);
    }
}

bool UDispatchMissionManagerComponent::IsMissionTimePaused() const
{
    const UDispatchSubsystem* Dispatch = GetDispatch();
    return Dispatch && Dispatch->IsPaused();
}

#pragma endregion API_TIME

#pragma region API_OFFERS

TArray<FDispatchMissionOffer> UDispatchMissionManagerComponent::GetOffers() const
{
    const UDispatchSubsystem* Dispatch = GetDispatch();
    return Dispatch ? Dispatch->GetOffers() : TArray<FDispatchMissionOffer>();
}

bool UDispatchMissionManagerComponent::TryGetOffer(const FGuid& OfferId, FDispatchMissionOffer& OutOffer) const
{
    const UDispatchSubsystem* Dispatch = GetDispatch();
    return Dispatch && Dispatch->TryGetOffer(OfferId, OutOffer);
}

TArray<FName> UDispatchMissionManagerComponent::PawnsToAgentIds(const TArray<APawn*>& Agents)
{
    TArray<FName> Ids;
    for (const APawn* Pawn : Agents)
    {
        const FName Id = UDispatchSubsystem::GetAgentIdOfPawn(Pawn);
        if (!Id.IsNone())
        {
            Ids.AddUnique(Id);
        }
    }
    return Ids;
}

bool UDispatchMissionManagerComponent::AcceptOffer(const FGuid& OfferId, const TArray<APawn*>& SelectedAgents)
{
    UDispatchSubsystem* Dispatch = GetDispatch();
    return Dispatch && Dispatch->AcceptOffer(OfferId, PawnsToAgentIds(SelectedAgents)).IsValid();
}

bool UDispatchMissionManagerComponent::DeclineOffer(const FGuid& OfferId)
{
    UDispatchSubsystem* Dispatch = GetDispatch();
    return Dispatch && Dispatch->DeclineOffer(OfferId);
}

#pragma endregion API_OFFERS

#pragma region API_SUCCESS

bool UDispatchMissionManagerComponent::IsAgentBusy(APawn* Agent) const
{
    const UDispatchSubsystem* Dispatch = GetDispatch();
    return Dispatch && Dispatch->IsAgentBusy(UDispatchSubsystem::GetAgentIdOfPawn(Agent));
}

bool UDispatchMissionManagerComponent::ComputeOfferSuccessChance(const FGuid& OfferId, const TArray<APawn*>& SelectedAgents, float& OutChance01, FDispatchMissionSuccessBreakdown& OutBreakdown) const
{
    const UDispatchSubsystem* Dispatch = GetDispatch();
    if (!Dispatch)
    {
        OutChance01 = 0.f;
        OutBreakdown = FDispatchMissionSuccessBreakdown();
        return false;
    }
    return Dispatch->ComputeOfferSuccessChance(OfferId, PawnsToAgentIds(SelectedAgents), OutChance01, OutBreakdown);
}

float UDispatchMissionManagerComponent::ComputeSuccessChance(const UDispatchMissionDefinition* Definition, const FDispatchMissionDifficulty& Difficulty, EDispatchMissionLocation Location, const TArray<APawn*>& Agents, FDispatchMissionSuccessBreakdown& OutBreakdown)
{
    OutBreakdown = FDispatchMissionSuccessBreakdown();
    const UDispatchSubsystem* Dispatch = nullptr;
    for (const APawn* Pawn : Agents)
    {
        if (Pawn)
        {
            Dispatch = UDispatchSubsystem::Get(Pawn);
            break;
        }
    }
    if (!Dispatch || !Definition)
    {
        OutBreakdown.baseChance01 = Definition ? FMath::Clamp(Definition->successModel.baseSuccessChance01, 0.f, 1.f) : 0.f;
        OutBreakdown.finalChance01 = OutBreakdown.baseChance01;
        return OutBreakdown.finalChance01;
    }
    return Dispatch->ComputeSuccessChance(Definition, Difficulty, FDispatchMissionTarget(), PawnsToAgentIds(Agents), OutBreakdown);
}

#pragma endregion API_SUCCESS

#pragma region API_MISSIONS

TArray<FDispatchActiveMission> UDispatchMissionManagerComponent::GetActiveMissions() const
{
    const UDispatchSubsystem* Dispatch = GetDispatch();
    return Dispatch ? Dispatch->GetActiveMissions() : TArray<FDispatchActiveMission>();
}

bool UDispatchMissionManagerComponent::TryGetActiveMission(const FGuid& MissionId, FDispatchActiveMission& OutMission) const
{
    const UDispatchSubsystem* Dispatch = GetDispatch();
    return Dispatch && Dispatch->TryGetActiveMission(MissionId, OutMission);
}

bool UDispatchMissionManagerComponent::TryGetActiveMissionFromOffer(const FGuid& SourceOfferId, FDispatchActiveMission& OutMission) const
{
    const UDispatchSubsystem* Dispatch = GetDispatch();
    return Dispatch && Dispatch->TryGetActiveMissionFromOffer(SourceOfferId, OutMission);
}

#pragma endregion API_MISSIONS

#pragma region INTERNAL

void UDispatchMissionManagerComponent::HandleOfferAdded(const FGuid& OfferId)
{
    UDispatchSubsystem* Dispatch = GetDispatch();
    FDispatchMissionOffer Offer;
    if (!Dispatch || !Dispatch->TryGetOffer(OfferId, Offer))
    {
        return;
    }

    ADispatchMissionSiteActor* Site = bUseMissionSites ? PickMissionSite(Offer) : nullptr;
    FVector Location = Offer.worldLocation;
    if (Site)
    {
        Location = Site->GetActorLocation();
    }
    else if (Location.IsNearlyZero())
    {
        Location = GetFallbackWorldLocation(OfferId);
    }
    Dispatch->SetOfferPresentation(OfferId, Site, Location);

    if (Site)
    {
        siteByOffer.Add(OfferId, Site);
        Site->SetOfferActive(true);
    }
    OnOfferAdded.Broadcast(OfferId);
}

void UDispatchMissionManagerComponent::HandleOfferRemoved(const FGuid& OfferId)
{
    TWeakObjectPtr<ADispatchMissionSiteActor> Site;
    if (siteByOffer.RemoveAndCopyValue(OfferId, Site) && Site.IsValid())
    {
        Site->SetOfferActive(false);
    }
    OnOfferRemoved.Broadcast(OfferId);
}

void UDispatchMissionManagerComponent::HandleOfferExpired(const FGuid& OfferId)
{
    if (const TWeakObjectPtr<ADispatchMissionSiteActor>* Site = siteByOffer.Find(OfferId))
    {
        if (Site->IsValid())
        {
            Site->Get()->SetOfferActive(false);
            Site->Get()->PlayOfferExpiredPulse();
        }
    }
    OnOfferExpired.Broadcast(OfferId);
}

void UDispatchMissionManagerComponent::HandleOfferAccepted(const FGuid& OfferId, const FGuid& MissionId)
{
    if (const TWeakObjectPtr<ADispatchMissionSiteActor>* Site = siteByOffer.Find(OfferId))
    {
        siteByMission.Add(MissionId, *Site);
        if (Site->IsValid())
        {
            // From offer highlight to mission highlight.
            Site->Get()->SetOfferActive(false);
        }
    }
    OnOfferAccepted.Broadcast(OfferId);
}

void UDispatchMissionManagerComponent::HandleMissionStateChanged(const FGuid& MissionId, EDispatchMissionState NewState)
{
    if (const TWeakObjectPtr<ADispatchMissionSiteActor>* Site = siteByMission.Find(MissionId))
    {
        if (Site->IsValid())
        {
            Site->Get()->SetMissionState(NewState);
        }
    }
    OnMissionStateChanged.Broadcast(MissionId, NewState);
}

void UDispatchMissionManagerComponent::HandleMissionProgress(const FGuid& MissionId, float Progress01)
{
    OnMissionProgress.Broadcast(MissionId, Progress01);
}

void UDispatchMissionManagerComponent::HandlePausedChanged(bool bPaused)
{
    OnMissionTimePausedChanged.Broadcast(bPaused);
}

void UDispatchMissionManagerComponent::HandleRestored()
{
    for (const TPair<FGuid, TWeakObjectPtr<ADispatchMissionSiteActor>>& Pair : siteByOffer)
    {
        if (Pair.Value.IsValid())
        {
            Pair.Value->SetOfferActive(false);
        }
    }
    for (const TPair<FGuid, TWeakObjectPtr<ADispatchMissionSiteActor>>& Pair : siteByMission)
    {
        if (Pair.Value.IsValid())
        {
            Pair.Value->SetMissionState(EDispatchMissionState::None);
        }
    }
    siteByOffer.Reset();
    siteByMission.Reset();

    UDispatchSubsystem* Dispatch = GetDispatch();
    if (!Dispatch)
    {
        return;
    }
    for (const FDispatchMissionOffer& Offer : Dispatch->GetOffers())
    {
        HandleOfferAdded(Offer.offerId);
    }
    for (const FDispatchActiveMission& Mission : Dispatch->GetActiveMissions())
    {
        if (ADispatchMissionSiteActor* Site = Mission.locationActor.Get())
        {
            siteByMission.Add(Mission.missionId, Site);
            Site->SetMissionState(Mission.state);
        }
        OnMissionStateChanged.Broadcast(Mission.missionId, Mission.state);
    }
}

ADispatchMissionSiteActor* UDispatchMissionManagerComponent::PickMissionSite(const FDispatchMissionOffer& Offer) const
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return nullptr;
    }

    TSet<const ADispatchMissionSiteActor*> Used;
    for (const TPair<FGuid, TWeakObjectPtr<ADispatchMissionSiteActor>>& Pair : siteByOffer)
    {
        Used.Add(Pair.Value.Get());
    }
    if (const UDispatchSubsystem* Dispatch = GetDispatch())
    {
        for (const FDispatchActiveMission& Mission : Dispatch->GetActiveMissions())
        {
            if (!Mission.IsFinished())
            {
                Used.Add(Mission.locationActor.Get());
            }
        }
    }

    ADispatchMissionSiteActor* BestZone = nullptr;
    int32 BestDepth = -1;
    TArray<ADispatchMissionSiteActor*> Exact;
    TArray<ADispatchMissionSiteActor*> Any;
    TArray<ADispatchMissionSiteActor*> All;

    for (TActorIterator<ADispatchMissionSiteActor> It(World); It; ++It)
    {
        ADispatchMissionSiteActor* Site = *It;
        if (!Site || Used.Contains(Site))
        {
            continue;
        }
        All.Add(Site);

        const FGameplayTag SiteZone = Site->GetZoneTag();
        if (Offer.target.Zone.IsValid() && SiteZone.IsValid() && Offer.target.Zone.MatchesTag(SiteZone))
        {
            // The most specific site wins (Zone.Food.Kitchen over Zone.Food).
            int32 Depth = 0;
            for (const TCHAR C : SiteZone.ToString())
            {
                Depth += (C == TEXT('.')) ? 1 : 0;
            }
            if (Depth > BestDepth)
            {
                BestDepth = Depth;
                BestZone = Site;
            }
        }
        else if (Offer.missionLocation != EDispatchMissionLocation::Any && Site->GetMissionLocation() == Offer.missionLocation)
        {
            Exact.Add(Site);
        }
        else if (Site->GetMissionLocation() == EDispatchMissionLocation::Any)
        {
            Any.Add(Site);
        }
    }

    if (BestZone)
    {
        return BestZone;
    }
    // Deterministic pick per offer so the same offer always lands on the same site.
    const uint32 Hash = GetTypeHash(Offer.offerId);
    if (Exact.Num() > 0)
    {
        return Exact[Hash % Exact.Num()];
    }
    if (Offer.target.Zone.IsValid())
    {
        // A zone without a site on this map: show it on a generic site rather than a wrong room.
        return Any.Num() > 0 ? Any[Hash % Any.Num()] : nullptr;
    }
    if (Any.Num() > 0)
    {
        return Any[Hash % Any.Num()];
    }
    return All.Num() > 0 ? All[Hash % All.Num()] : nullptr;
}

FVector UDispatchMissionManagerComponent::GetFallbackWorldLocation(const FGuid& Seed) const
{
    FRandomStream Rng(static_cast<int32>(GetTypeHash(Seed)));
    const FVector Origin = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
    return Origin + FVector(Rng.FRandRange(-800.f, 800.f), Rng.FRandRange(-800.f, 800.f), 0.f);
}

#pragma endregion INTERNAL
