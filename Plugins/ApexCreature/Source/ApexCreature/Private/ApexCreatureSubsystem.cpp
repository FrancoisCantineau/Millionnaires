#include "ApexCreatureSubsystem.h"

#include "ApexCreatureDefinition.h"
#include "ApexCreatureLog.h"
#include "ApexCreatureTags.h"
#include "ApexGlowComponent.h"
#include "ApexLureComponent.h"

#include "Beat/GameplayBeatSubsystem.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Event/GameplayEventBus.h"
#include "Time/GameClockSubsystem.h"

#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "StructUtils/InstancedStruct.h"

bool UApexCreatureSubsystem::bDebugDraw = false;

namespace ApexCreaturePrivate
{
	/** A big time jump is cut in slices of this many game seconds, so it still travels step by step. */
	constexpr double MaxStepSeconds = 300.0;
	/** Real seconds between two reads of the player's zone, and two tries to appear. */
	constexpr float PlayerZoneInterval = 0.5f;
	constexpr float AppearRetrySeconds = 3.f;
	/** Going straight back where it came from is this much less likely. */
	constexpr float BacktrackWeight = 0.25f;
	/** Strongest feeling in a zone next to it. */
	constexpr float NextDoorPresence = 0.15f;

	const TCHAR* PhaseName(EApexPhase Phase)
	{
		switch (Phase)
		{
		case EApexPhase::Dormant: return TEXT("dormant");
		case EApexPhase::Prowling: return TEXT("prowling");
		case EApexPhase::Near: return TEXT("near");
		case EApexPhase::Manifested: return TEXT("manifested");
		default: return TEXT("leaving");
		}
	}

	FName OutcomeName(EApexOutcome Outcome)
	{
		switch (Outcome)
		{
		case EApexOutcome::Sated: return TEXT("Sated");
		case EApexOutcome::Repelled: return TEXT("Repelled");
		case EApexOutcome::Starved: return TEXT("Starved");
		default: return TEXT("Bored");
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Life
// ---------------------------------------------------------------------------------------------

void UApexCreatureSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameClockSubsystem* Clock = Collection.InitializeDependency<UGameClockSubsystem>();
	Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("ApexCreature"), this);
	}
	if (Clock)
	{
		Clock->OnTimeRebased.AddDynamic(this, &UApexCreatureSubsystem::HandleClockRebased);
		bClockBound = true;
	}

	const UApexCreatureSettings* Settings = GetDefault<UApexCreatureSettings>();
	Definition = Settings->Definition.LoadSynchronous();
	if (!Definition && !Settings->Definition.IsNull())
	{
		UE_LOG(LogApexCreature, Warning, TEXT("Apex creature definition %s could not be loaded: no apex creature."), *Settings->Definition.ToString());
	}
	ResetApex();
}

void UApexCreatureSubsystem::Deinitialize()
{
	if (bClockBound)
	{
		if (UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr)
		{
			Clock->OnTimeRebased.RemoveDynamic(this, &UApexCreatureSubsystem::HandleClockRebased);
		}
		bClockBound = false;
	}
	ZoneResolvers.Reset();
	ZoneNameResolvers.Reset();
	AppearResolver = nullptr;
	Lures.Reset();
	Pawn.Reset();
	Super::Deinitialize();
}

UApexCreatureSubsystem* UApexCreatureSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UApexCreatureSubsystem>() : nullptr;
}

void UApexCreatureSubsystem::ResetApex()
{
	DestroyPawn();
	PendingOutcome.Reset();
	Zone = FGameplayTag();
	PreviousZone = FGameplayTag();
	Appetite = 0.f;
	Satiety = 0.f;
	Resolve = 1.f;
	Visits = 0;
	VisitLeft = 0.0;
	ZoneLeft = 0.0;
	RestLeft = Definition ? HoursToSeconds(Definition->GraceHours) : 0.0;
	SetPhase(EApexPhase::Dormant);
}

// ---------------------------------------------------------------------------------------------
// Tick
// ---------------------------------------------------------------------------------------------

TStatId UApexCreatureSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UApexCreatureSubsystem, STATGROUP_Tickables);
}

ETickableTickType UApexCreatureSubsystem::GetTickableTickType() const
{
	return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional;
}

bool UApexCreatureSubsystem::IsTickable() const
{
	const UWorld* World = GetTickableGameObjectWorld();
	return Definition && World && World->IsGameWorld() && !World->IsPaused();
}

UWorld* UApexCreatureSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetWorld() : nullptr;
}

double UApexCreatureSubsystem::Now() const
{
	if (const UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr)
	{
		return Clock->GetGameTimeSeconds();
	}
	const UWorld* World = GetTickableGameObjectWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

double UApexCreatureSubsystem::HoursToSeconds(float Hours) const
{
	if (const UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr)
	{
		return Clock->HoursToGameSeconds(Hours);
	}
	return static_cast<double>(Hours) * 3600.0;
}

float UApexCreatureSubsystem::RandomInRange(const FVector2D& Range)
{
	return FMath::FRandRange(static_cast<float>(FMath::Min(Range.X, Range.Y)), static_cast<float>(FMath::Max(Range.X, Range.Y)));
}

APawn* UApexCreatureSubsystem::GetPlayer() const
{
	const UWorld* World = GetTickableGameObjectWorld();
	return World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
}

void UApexCreatureSubsystem::HandleClockRebased(double Delta)
{
	if (LastSimTime >= 0.0)
	{
		LastSimTime += Delta; // the time was set, it did not pass
	}
}

void UApexCreatureSubsystem::Tick(float DeltaTime)
{
	PlayerZoneTimer -= DeltaTime;
	if (PlayerZoneTimer <= 0.f)
	{
		PlayerZoneTimer = ApexCreaturePrivate::PlayerZoneInterval;
		UpdatePlayerZone();
	}

	const double Time = Now();
	if (LastSimTime < 0.0 || Time < LastSimTime)
	{
		LastSimTime = Time;
	}
	double Left = Time - LastSimTime;
	LastSimTime = Time;
	if (GetDefault<UApexCreatureSettings>()->bEnabled && PauseReasons.Num() == 0)
	{
		while (Left > 0.0)
		{
			const double Step = FMath::Min(Left, ApexCreaturePrivate::MaxStepSeconds);
			Left -= Step;
			Simulate(Step);
		}
	}
	TickEncounter(DeltaTime);

	if (bDebugDraw && GEngine)
	{
		const FString Text = FString::Printf(
			TEXT("Apex: %s  zone %s  player %s\n  appetite %.2f  rest %.0f  visit %.0f  next hop %.0f (game s)\n  presence %.2f  satiety %.2f  resolve %.2f  starve %.0f s  body %.0f s  lures %d"),
			ApexCreaturePrivate::PhaseName(Phase), *Zone.ToString(), *PlayerZone.ToString(), Appetite, RestLeft, VisitLeft, ZoneLeft,
			GetPresence01(), Satiety, Resolve, StarveElapsed, BodyElapsed, Lures.Num());
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(reinterpret_cast<UPTRINT>(this)), 0.f, FColor(200, 230, 255), Text);
	}
}

void UApexCreatureSubsystem::UpdatePlayerZone()
{
	const APawn* Player = GetPlayer();
	FGameplayTag Found;
	if (Player)
	{
		for (const FZoneResolver& Resolver : ZoneResolvers)
		{
			Found = Resolver.Resolve ? Resolver.Resolve(Player->GetActorLocation()) : FGameplayTag();
			if (Found.IsValid())
			{
				break;
			}
		}
	}
	// Between two volumes: the last known zone still holds, or a doorway would end an encounter.
	if (Found.IsValid() || !Player)
	{
		PlayerZone = Found;
	}
}

void UApexCreatureSubsystem::Simulate(double DeltaGameSeconds)
{
	if (Phase == EApexPhase::Dormant)
	{
		if (RestLeft > 0.0)
		{
			RestLeft -= DeltaGameSeconds;
			return;
		}
		const double HourSeconds = FMath::Max(HoursToSeconds(1.f), 1.0);
		float PerHour = 1.f / FMath::Max(Definition->HoursToHunger, 0.1f);
		for (const TPair<FName, float>& Source : AppetiteSources)
		{
			PerHour += Source.Value;
		}
		AddAppetite(FMath::Max(PerHour, 0.f) * static_cast<float>(DeltaGameSeconds / HourSeconds));
		if (Appetite >= 1.f && !Wake(FGameplayTag()))
		{
			// Every zone is closed or safe: it keeps sleeping a little.
			RestLeft = HoursToSeconds(1.f);
		}
		return;
	}

	if (Phase != EApexPhase::Prowling)
	{
		return; // an encounter runs on real time
	}

	VisitLeft -= DeltaGameSeconds;
	ZoneLeft -= DeltaGameSeconds;
	if (IsWithPlayer())
	{
		EnterNear();
		return;
	}
	if (VisitLeft <= 0.0)
	{
		FallAsleep(EApexOutcome::Bored);
		return;
	}
	const bool bClosed = HasZones() && GetZoneAttraction(Zone) <= 0.f;
	if (ZoneLeft <= 0.0 || bClosed)
	{
		if (!bClosed)
		{
			DrainZone(); // may close the zone behind it (a bridge cuts its power)
		}
		if (!Hop())
		{
			if (bClosed)
			{
				FallAsleep(EApexOutcome::Starved);
				return;
			}
			ZoneLeft = HoursToSeconds(RandomInRange(Definition->HoursPerZone));
		}
	}
}

void UApexCreatureSubsystem::TickEncounter(float DeltaTime)
{
	if (Phase == EApexPhase::Leaving)
	{
		FadeLeft -= DeltaTime;
		if (FadeLeft > 0.f && Pawn.IsValid())
		{
			return;
		}
		DestroyPawn();
		if (PendingOutcome.IsSet())
		{
			const EApexOutcome Outcome = PendingOutcome.GetValue();
			PendingOutcome.Reset();
			FallAsleep(Outcome);
		}
		else
		{
			SetPhase(EApexPhase::Prowling);
		}
		return;
	}
	if (Phase != EApexPhase::Near && Phase != EApexPhase::Manifested)
	{
		return;
	}

	// Nothing to feed on here any more (a power cut...).
	const bool bClosed = HasZones() && GetZoneAttraction(Zone) <= 0.f;
	StarveElapsed = bClosed ? StarveElapsed + DeltaTime : 0.f;
	if (StarveElapsed >= Definition->StarveSeconds)
	{
		EndVisit(EApexOutcome::Starved);
		return;
	}

	if (Phase == EApexPhase::Near)
	{
		if (!IsWithPlayer())
		{
			ZoneLeft = HoursToSeconds(RandomInRange(Definition->HoursPerZone)) * 0.5;
			SetPhase(EApexPhase::Prowling); // it follows, or not
			return;
		}
		OmenElapsed += DeltaTime;
		RetryTimer -= DeltaTime;
		if (OmenElapsed >= OmenDuration && RetryTimer <= 0.f)
		{
			// Its omens go on in the meantime.
			RetryTimer = UGameplayBeatSubsystem::GetWait(GetTickableGameObjectWorld(), TEXT("Apex"), TEXT("ApexCreature"));
			if (RetryTimer <= 0.f)
			{
				RetryTimer = ApexCreaturePrivate::AppearRetrySeconds;
				if (TryManifest())
				{
					UGameplayBeatSubsystem::Report(GetTickableGameObjectWorld(), TEXT("Apex"), TEXT("ApexCreature"));
				}
			}
		}
		return;
	}

	// Manifested.
	const APawn* Body = Pawn.Get();
	const APawn* Player = GetPlayer();
	if (!Body)
	{
		// Its level was unloaded: the visit goes on without a body.
		ZoneLeft = HoursToSeconds(RandomInRange(Definition->HoursPerZone));
		SetPhase(EApexPhase::Prowling);
		return;
	}
	BodyElapsed += DeltaTime;
	if (BodyElapsed >= Definition->MaxBodySeconds)
	{
		EndVisit(EApexOutcome::Bored);
	}
	else if (!Player || FVector::Dist(Player->GetActorLocation(), Body->GetActorLocation()) > Definition->LoseDistance)
	{
		ZoneLeft = HoursToSeconds(RandomInRange(Definition->HoursPerZone));
		BeginFade();
	}
	else if (IsSafe(PlayerZone) && !IsSafe(Zone))
	{
		// The player reached a refuge: it does not follow.
		ZoneLeft = HoursToSeconds(RandomInRange(Definition->HoursPerZone));
		BeginFade();
	}
}

// ---------------------------------------------------------------------------------------------
// Zones
// ---------------------------------------------------------------------------------------------

bool UApexCreatureSubsystem::ZonesOverlap(const FGameplayTag& A, const FGameplayTag& B)
{
	return A.IsValid() && B.IsValid() && (A.MatchesTag(B) || B.MatchesTag(A));
}

bool UApexCreatureSubsystem::HasZones() const
{
	if (GetDefault<UApexCreatureSettings>()->ZoneLinks.Num() > 0)
	{
		return true;
	}
	for (const TPair<FName, TArray<FApexZoneLink>>& Pair : ExtraLinks)
	{
		if (Pair.Value.Num() > 0)
		{
			return true;
		}
	}
	return false;
}

bool UApexCreatureSubsystem::IsSafe(const FGameplayTag& InZone) const
{
	return InZone.IsValid() && InZone.MatchesAny(GetDefault<UApexCreatureSettings>()->SafeZones);
}

void UApexCreatureSubsystem::GetNodes(TArray<FGameplayTag>& OutNodes) const
{
	auto AddLinks = [&OutNodes](const TArray<FApexZoneLink>& Links)
	{
		for (const FApexZoneLink& Link : Links)
		{
			if (Link.IsValidLink())
			{
				OutNodes.AddUnique(Link.A);
				OutNodes.AddUnique(Link.B);
			}
		}
	};
	AddLinks(GetDefault<UApexCreatureSettings>()->ZoneLinks);
	for (const TPair<FName, TArray<FApexZoneLink>>& Pair : ExtraLinks)
	{
		AddLinks(Pair.Value);
	}
}

FGameplayTag UApexCreatureSubsystem::FindNode(const FGameplayTag& InZone) const
{
	FGameplayTag Best;
	if (InZone.IsValid())
	{
		TArray<FGameplayTag> Nodes;
		GetNodes(Nodes);
		for (const FGameplayTag& Node : Nodes)
		{
			if (InZone.MatchesTag(Node) && (!Best.IsValid() || Node.MatchesTag(Best)))
			{
				Best = Node;
			}
		}
	}
	return Best;
}

void UApexCreatureSubsystem::GetNeighbours(const FGameplayTag& InZone, TArray<FNeighbour>& OutNeighbours) const
{
	auto AddLinks = [&InZone, &OutNeighbours](const TArray<FApexZoneLink>& Links, FName Source)
	{
		for (const FApexZoneLink& Link : Links)
		{
			if (!Link.IsValidLink() || (Link.A != InZone && Link.B != InZone))
			{
				continue;
			}
			const FGameplayTag Other = Link.A == InZone ? Link.B : Link.A;
			// The first way there wins: settings before bridges.
			if (!OutNeighbours.ContainsByPredicate([&Other](const FNeighbour& Known) { return Known.Zone == Other; }))
			{
				OutNeighbours.Add({ Other, Source });
			}
		}
	};
	AddLinks(GetDefault<UApexCreatureSettings>()->ZoneLinks, NAME_None);
	for (const TPair<FName, TArray<FApexZoneLink>>& Pair : ExtraLinks)
	{
		AddLinks(Pair.Value, Pair.Key);
	}
}

float UApexCreatureSubsystem::GetZoneAttraction(FGameplayTag InZone) const
{
	float Attraction = 1.f;
	for (const TPair<FGameplayTag, TMap<FName, float>>& Entry : Attractions)
	{
		if (InZone.MatchesTag(Entry.Key))
		{
			for (const TPair<FName, float>& Modifier : Entry.Value)
			{
				Attraction *= Modifier.Value;
			}
		}
	}
	return FMath::Max(Attraction, 0.f);
}

FText UApexCreatureSubsystem::GetZoneDisplayName(const FGameplayTag& InZone) const
{
	for (const FZoneNameResolver& Resolver : ZoneNameResolvers)
	{
		const FText Name = Resolver.Resolve(InZone);
		if (!Name.IsEmpty())
		{
			return Name;
		}
	}
	FString Path = InZone.ToString();
	FString Last;
	return FText::FromString(Path.Split(TEXT("."), nullptr, &Last, ESearchCase::IgnoreCase, ESearchDir::FromEnd) ? Last : Path);
}

bool UApexCreatureSubsystem::IsWithPlayer() const
{
	if (!GetPlayer())
	{
		return false;
	}
	return HasZones() ? ZonesOverlap(Zone, PlayerZone) : true;
}

bool UApexCreatureSubsystem::PickEntryZone(FGameplayTag& OutZone)
{
	TArray<FGameplayTag> Nodes;
	GetNodes(Nodes);
	TArray<FNeighbour> NextToPlayer;
	GetNeighbours(FindNode(PlayerZone), NextToPlayer);

	TArray<TPair<FGameplayTag, float>> Candidates;
	float Total = 0.f;
	for (const FGameplayTag& Node : Nodes)
	{
		if (IsSafe(Node) || ZonesOverlap(Node, PlayerZone))
		{
			continue;
		}
		float Weight = GetZoneAttraction(Node);
		if (NextToPlayer.ContainsByPredicate([&Node](const FNeighbour& Next) { return Next.Zone == Node; }))
		{
			Weight *= 0.1f; // it should be felt coming
		}
		if (Weight > 0.f)
		{
			Candidates.Emplace(Node, Weight);
			Total += Weight;
		}
	}
	float Roll = FMath::FRandRange(0.f, Total);
	for (const TPair<FGameplayTag, float>& Candidate : Candidates)
	{
		OutZone = Candidate.Key;
		Roll -= Candidate.Value;
		if (Roll <= 0.f)
		{
			break;
		}
	}
	return Candidates.Num() > 0;
}

bool UApexCreatureSubsystem::Hop()
{
	TArray<FNeighbour> Neighbours;
	GetNeighbours(Zone, Neighbours);

	TArray<TPair<int32, float>> Candidates;
	float Total = 0.f;
	for (int32 Index = 0; Index < Neighbours.Num(); ++Index)
	{
		const FGameplayTag& Next = Neighbours[Index].Zone;
		float Weight = IsSafe(Next) ? 0.f : GetZoneAttraction(Next);
		if (ZonesOverlap(Next, PlayerZone))
		{
			Weight *= 1.f + Definition->PlayerPull;
		}
		if (Next == PreviousZone)
		{
			Weight *= ApexCreaturePrivate::BacktrackWeight;
		}
		if (Weight > 0.f)
		{
			Candidates.Emplace(Index, Weight);
			Total += Weight;
		}
	}
	if (Candidates.Num() == 0)
	{
		return false;
	}
	int32 Chosen = Candidates.Last().Key;
	float Roll = FMath::FRandRange(0.f, Total);
	for (const TPair<int32, float>& Candidate : Candidates)
	{
		Roll -= Candidate.Value;
		if (Roll <= 0.f)
		{
			Chosen = Candidate.Key;
			break;
		}
	}

	const FGameplayTag From = Zone;
	const FNeighbour To = Neighbours[Chosen];
	PreviousZone = From;
	Zone = To.Zone;
	ZoneLeft = HoursToSeconds(RandomInRange(Definition->HoursPerZone));
	UE_LOG(LogApexCreature, Log, TEXT("Apex creature: %s -> %s%s"), *From.ToString(), *Zone.ToString(),
		To.Source.IsNone() ? TEXT("") : *FString::Printf(TEXT(" (%s)"), *To.Source.ToString()));
	OnMovedNative.Broadcast(From, Zone, To.Source);
	Publish(ApexCreatureTags::Event_Apex_Moved);
	return true;
}

// ---------------------------------------------------------------------------------------------
// Phases
// ---------------------------------------------------------------------------------------------

void UApexCreatureSubsystem::SetPhase(EApexPhase NewPhase)
{
	if (Phase == NewPhase)
	{
		return;
	}
	const EApexPhase Old = Phase;
	Phase = NewPhase;
	UE_LOG(LogApexCreature, Log, TEXT("Apex creature: %s -> %s (%s)"), ApexCreaturePrivate::PhaseName(Old), ApexCreaturePrivate::PhaseName(NewPhase), *Zone.ToString());
	OnPhaseChangedNative.Broadcast(Old, NewPhase);
	OnPhaseChanged.Broadcast(Old, NewPhase);
}

bool UApexCreatureSubsystem::Wake(FGameplayTag InZone)
{
	if (!Definition || Phase != EApexPhase::Dormant)
	{
		return false;
	}
	FGameplayTag Entry = FindNode(InZone);
	if (!Entry.IsValid() && HasZones() && !PickEntryZone(Entry))
	{
		return false;
	}
	Zone = Entry;
	PreviousZone = FGameplayTag();
	Appetite = 0.f;
	Satiety = 0.f;
	Resolve = 1.f;
	RestLeft = 0.0;
	VisitLeft = HoursToSeconds(Definition->VisitHours);
	ZoneLeft = HoursToSeconds(RandomInRange(Definition->HoursPerZone));
	++Visits;
	SetPhase(EApexPhase::Prowling);
	Publish(ApexCreatureTags::Event_Apex_Stirring);
	return true;
}

bool UApexCreatureSubsystem::BringNear()
{
	if (!Definition || !GetPlayer() || Phase == EApexPhase::Manifested || Phase == EApexPhase::Leaving)
	{
		return false;
	}
	UpdatePlayerZone();
	if (Phase == EApexPhase::Dormant && !Wake(PlayerZone))
	{
		return false;
	}
	// The exact zone, even outside the links (a test room): it must overlap the player's.
	if (HasZones() && !ZonesOverlap(Zone, PlayerZone))
	{
		if (!PlayerZone.IsValid())
		{
			return false;
		}
		const FGameplayTag Node = FindNode(PlayerZone);
		Zone = Node.IsValid() ? Node : PlayerZone;
	}
	if (Phase == EApexPhase::Prowling)
	{
		EnterNear();
	}
	return Phase == EApexPhase::Near;
}

bool UApexCreatureSubsystem::ShowNow()
{
	return (Phase == EApexPhase::Near || BringNear()) && TryManifest();
}

void UApexCreatureSubsystem::EnterNear()
{
	OmenElapsed = 0.f;
	OmenDuration = FMath::Max(RandomInRange(Definition->OmenSeconds), 0.1f);
	RetryTimer = 0.f;
	StarveElapsed = 0.f;
	SetPhase(EApexPhase::Near);
	Publish(ApexCreatureTags::Event_Apex_Near);
}

float UApexCreatureSubsystem::GetPresence01() const
{
	switch (Phase)
	{
	case EApexPhase::Manifested:
	case EApexPhase::Leaving:
		return 1.f;
	case EApexPhase::Near:
		return FMath::Lerp(ApexCreaturePrivate::NextDoorPresence, 0.9f, FMath::Clamp(OmenElapsed / OmenDuration, 0.f, 1.f));
	case EApexPhase::Prowling:
	{
		TArray<FNeighbour> Neighbours;
		GetNeighbours(Zone, Neighbours);
		const FGameplayTag Player = PlayerZone;
		return Neighbours.ContainsByPredicate([&Player](const FNeighbour& Next) { return ZonesOverlap(Next.Zone, Player); })
			? ApexCreaturePrivate::NextDoorPresence : 0.f;
	}
	default:
		return 0.f;
	}
}

bool UApexCreatureSubsystem::FindFallbackSpot(UWorld& World, APawn& Player, FVector& OutFeet) const
{
	const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World);
	if (!Nav)
	{
		return false;
	}
	const float MinDistance = static_cast<float>(FMath::Min(Definition->AppearDistance.X, Definition->AppearDistance.Y));
	const float MaxDistance = static_cast<float>(FMath::Max(Definition->AppearDistance.X, Definition->AppearDistance.Y));
	const FVector Eyes = Player.GetPawnViewLocation();
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(&Player);
	for (int32 Try = 0; Try < 24; ++Try)
	{
		FNavLocation Spot;
		if (Nav->GetRandomReachablePointInRadius(Player.GetActorLocation(), MaxDistance, Spot)
			&& FVector::Dist(Spot.Location, Player.GetActorLocation()) >= MinDistance
			&& World.LineTraceTestByChannel(Eyes, Spot.Location + FVector(0.f, 0.f, 120.f), ECC_Visibility, Params))
		{
			OutFeet = Spot.Location;
			return true;
		}
	}
	return false;
}

bool UApexCreatureSubsystem::TryManifest()
{
	UWorld* World = GetTickableGameObjectWorld();
	APawn* Player = GetPlayer();
	UClass* Class = Definition ? Definition->PawnClass.LoadSynchronous() : nullptr;
	if (!World || !Player || !Class)
	{
		return false;
	}
	FVector Feet;
	const bool bFound = AppearResolver ? AppearResolver(*World, *Player, Feet) : FindFallbackSpot(*World, *Player, Feet);
	if (!bFound)
	{
		return false;
	}

	FVector Location = Feet;
	if (const ACharacter* Default = Cast<ACharacter>(Class->GetDefaultObject()))
	{
		Location.Z += Default->GetCapsuleComponent() ? Default->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	}
	const FRotator Rotation(0.f, (Player->GetActorLocation() - Location).Rotation().Yaw, 0.f);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
	APawn* Body = World->SpawnActor<APawn>(Class, Location, Rotation, Params);
	if (!Body)
	{
		return false;
	}
	Pawn = Body;
	Body->OnDestroyed.AddDynamic(this, &UApexCreatureSubsystem::HandlePawnDestroyed);
	if (!Body->FindComponentByClass<UApexGlowComponent>())
	{
		UApexGlowComponent* Glow = NewObject<UApexGlowComponent>(Body, TEXT("ApexGlow"));
		Glow->RegisterComponent();
	}
	if (!Body->GetController())
	{
		Body->SpawnDefaultController();
	}

	BodyElapsed = 0.f;
	StarveElapsed = 0.f;
	Resolve = 1.f;
	SetPhase(EApexPhase::Manifested);
	Publish(ApexCreatureTags::Event_Apex_Manifested, 0.f, NAME_None, nullptr, Player);
	return true;
}

void UApexCreatureSubsystem::BeginFade()
{
	FadeLeft = Definition->FadeSeconds;
	if (const APawn* Body = Pawn.Get())
	{
		if (UApexGlowComponent* Glow = Body->FindComponentByClass<UApexGlowComponent>())
		{
			Glow->FadeOut(FadeLeft);
		}
	}
	SetPhase(EApexPhase::Leaving);
}

void UApexCreatureSubsystem::DestroyPawn()
{
	APawn* Body = Pawn.Get();
	Pawn.Reset();
	if (!Body)
	{
		return;
	}
	Body->OnDestroyed.RemoveDynamic(this, &UApexCreatureSubsystem::HandlePawnDestroyed);
	if (AController* Controller = Body->GetController())
	{
		Controller->UnPossess();
		Controller->Destroy();
	}
	Body->Destroy();
}

void UApexCreatureSubsystem::HandlePawnDestroyed(AActor* Actor)
{
	if (Actor != Pawn.Get(/*bEvenIfPendingKill*/ true))
	{
		return;
	}
	// Something killed the body: that is not the end of it, only of this visit.
	Pawn.Reset();
	if (Phase == EApexPhase::Manifested)
	{
		PendingOutcome.Reset();
		FallAsleep(EApexOutcome::Repelled);
	}
}

void UApexCreatureSubsystem::EndVisit(EApexOutcome Outcome)
{
	if (!Definition || Phase == EApexPhase::Dormant)
	{
		return;
	}
	if (Phase == EApexPhase::Manifested || Phase == EApexPhase::Leaving)
	{
		if (!PendingOutcome.IsSet())
		{
			PendingOutcome = Outcome;
		}
		if (Phase == EApexPhase::Manifested)
		{
			BeginFade();
		}
		return;
	}
	FallAsleep(Outcome);
}

void UApexCreatureSubsystem::FallAsleep(EApexOutcome Outcome)
{
	if (Outcome == EApexOutcome::Sated)
	{
		DrainZone();
	}
	const bool bDrivenOff = Outcome == EApexOutcome::Repelled || Outcome == EApexOutcome::Starved;
	RestLeft = HoursToSeconds(RandomInRange(Definition->RestHours) * (bDrivenOff ? Definition->DrivenOffRestMultiplier : 1.f));
	Appetite = 0.f;
	Publish(ApexCreatureTags::Event_Apex_Left, 0.f, ApexCreaturePrivate::OutcomeName(Outcome));
	Satiety = 0.f;
	PreviousZone = FGameplayTag();
	Zone = FGameplayTag();
	SetPhase(EApexPhase::Dormant);
	OnLeftNative.Broadcast(Outcome);
}

void UApexCreatureSubsystem::DrainZone()
{
	if (Zone.IsValid())
	{
		const FGameplayTag Drained = Zone;
		OnZoneDrainedNative.Broadcast(Drained);
		Publish(ApexCreatureTags::Event_Apex_ZoneDrained);
	}
}

// ---------------------------------------------------------------------------------------------
// Driving it
// ---------------------------------------------------------------------------------------------

void UApexCreatureSubsystem::AddAppetite(float Amount)
{
	if (Phase == EApexPhase::Dormant && RestLeft <= 0.0)
	{
		Appetite = FMath::Clamp(Appetite + Amount * GetDefault<UApexCreatureSettings>()->AppetiteMultiplier, 0.f, 1.f);
	}
}

void UApexCreatureSubsystem::SetAppetiteSource(FName Source, float PerHour)
{
	if (FMath::IsNearlyZero(PerHour))
	{
		AppetiteSources.Remove(Source);
	}
	else
	{
		AppetiteSources.Add(Source, PerHour);
	}
}

void UApexCreatureSubsystem::SetZoneAttraction(FGameplayTag InZone, FName Source, float Multiplier)
{
	if (!InZone.IsValid())
	{
		return;
	}
	if (FMath::IsNearlyEqual(Multiplier, 1.f))
	{
		if (TMap<FName, float>* Modifiers = Attractions.Find(InZone))
		{
			Modifiers->Remove(Source);
			if (Modifiers->Num() == 0)
			{
				Attractions.Remove(InZone);
			}
		}
		return;
	}
	Attractions.FindOrAdd(InZone).Add(Source, FMath::Max(Multiplier, 0.f));
}

void UApexCreatureSubsystem::SetExtraLinks(FName Source, const TArray<FApexZoneLink>& Links)
{
	if (Links.Num() == 0)
	{
		ExtraLinks.Remove(Source);
	}
	else
	{
		ExtraLinks.Add(Source, Links);
	}
}

void UApexCreatureSubsystem::NotifyDrank(FVector Location, float Amount)
{
	if (Phase != EApexPhase::Manifested || Amount <= 0.f)
	{
		return;
	}
	Satiety = FMath::Min(Satiety + Amount, 1.f);
	StarveElapsed = 0.f;
	OnDrankNative.Broadcast(Location, Amount);
	Publish(ApexCreatureTags::Event_Apex_Drank, Amount, NAME_None, &Location);
	if (Satiety >= 1.f - KINDA_SMALL_NUMBER)
	{
		EndVisit(EApexOutcome::Sated);
	}
}

void UApexCreatureSubsystem::NotifyTouched(AActor* Victim)
{
	if (Phase != EApexPhase::Manifested || !Victim)
	{
		return;
	}
	const FVector Location = Victim->GetActorLocation();
	Publish(ApexCreatureTags::Event_Apex_Touched, Definition->TouchSatiety, NAME_None, &Location, Victim);
	NotifyDrank(Location, Definition->TouchSatiety);
}

void UApexCreatureSubsystem::Repel(float Amount)
{
	if (Phase != EApexPhase::Manifested || Amount <= 0.f)
	{
		return;
	}
	Resolve -= Amount;
	if (Resolve <= 0.f)
	{
		EndVisit(EApexOutcome::Repelled);
	}
}

void UApexCreatureSubsystem::SetPaused(FName Reason, bool bPaused)
{
	if (bPaused)
	{
		PauseReasons.Add(Reason);
	}
	else
	{
		PauseReasons.Remove(Reason);
	}
}

// ---------------------------------------------------------------------------------------------
// Bridges, lures, bus
// ---------------------------------------------------------------------------------------------

void UApexCreatureSubsystem::AddZoneResolver(FName Source, int32 Priority, TFunction<FGameplayTag(const FVector&)> Resolver)
{
	ZoneResolvers.RemoveAll([Source](const FZoneResolver& Known) { return Known.Source == Source; });
	if (Resolver)
	{
		FZoneResolver Entry;
		Entry.Source = Source;
		Entry.Priority = Priority;
		Entry.Resolve = MoveTemp(Resolver);
		ZoneResolvers.Add(MoveTemp(Entry));
		ZoneResolvers.StableSort([](const FZoneResolver& A, const FZoneResolver& B) { return A.Priority > B.Priority; });
	}
}

void UApexCreatureSubsystem::AddZoneNameResolver(FName Source, int32 Priority, TFunction<FText(const FGameplayTag&)> Resolver)
{
	ZoneNameResolvers.RemoveAll([Source](const FZoneNameResolver& Known) { return Known.Source == Source; });
	if (Resolver)
	{
		FZoneNameResolver Entry;
		Entry.Source = Source;
		Entry.Priority = Priority;
		Entry.Resolve = MoveTemp(Resolver);
		ZoneNameResolvers.Add(MoveTemp(Entry));
		ZoneNameResolvers.StableSort([](const FZoneNameResolver& A, const FZoneNameResolver& B) { return A.Priority > B.Priority; });
	}
}

void UApexCreatureSubsystem::RegisterLure(UApexLureComponent* Lure)
{
	if (Lure)
	{
		Lures.AddUnique(Lure);
	}
}

void UApexCreatureSubsystem::UnregisterLure(UApexLureComponent* Lure)
{
	Lures.Remove(Lure);
	Lures.RemoveAll([](const TWeakObjectPtr<UApexLureComponent>& Weak) { return !Weak.IsValid(); });
}

void UApexCreatureSubsystem::Publish(const FGameplayTag& EventTag, float Magnitude, FName Name, const FVector* Location, AActor* Instigator) const
{
	UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, Pawn.Get(), Instigator);
	Context.Magnitude = Magnitude;
	Context.Name = Name;
	if (Location)
	{
		Context.Location = *Location;
	}
	if (Zone.IsValid())
	{
		Context.AdditionalTags.AddTag(Zone);
	}
	Bus->Broadcast(EventTag, Context);
}

// ---------------------------------------------------------------------------------------------
// Save
// ---------------------------------------------------------------------------------------------

FInstancedStruct UApexCreatureSubsystem::CaptureState_Implementation() const
{
	FApexCreatureSaveData Data;
	// A visit about to end is saved as over: its body is already fading.
	Data.bAwake = Phase != EApexPhase::Dormant && !PendingOutcome.IsSet();
	Data.Zone = Data.bAwake ? Zone : FGameplayTag();
	Data.Appetite = Appetite;
	Data.RestLeft = PendingOutcome.IsSet() && Definition ? HoursToSeconds(static_cast<float>(Definition->RestHours.X)) : RestLeft;
	Data.VisitLeft = VisitLeft;
	Data.ZoneLeft = ZoneLeft;
	Data.Satiety = Data.bAwake ? Satiety : 0.f;
	Data.Visits = Visits;
	return FInstancedStruct::Make(Data);
}

void UApexCreatureSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FApexCreatureSaveData* Data = InState.GetPtr<FApexCreatureSaveData>();
	if (!Data)
	{
		return;
	}
	DestroyPawn();
	PendingOutcome.Reset();
	// Listeners forget the visit in progress before they hear of the restored one.
	Zone = FGameplayTag();
	SetPhase(EApexPhase::Dormant);
	Zone = Data->Zone;
	PreviousZone = FGameplayTag();
	Appetite = FMath::Clamp(Data->Appetite, 0.f, 1.f);
	Satiety = FMath::Clamp(Data->Satiety, 0.f, 0.99f);
	Resolve = 1.f;
	RestLeft = Data->RestLeft;
	VisitLeft = Data->VisitLeft;
	ZoneLeft = Data->ZoneLeft;
	Visits = Data->Visits;
	LastSimTime = Now();
	// It never waits behind a loading screen: near or not, omens start again.
	SetPhase(Data->bAwake ? EApexPhase::Prowling : EApexPhase::Dormant);
}
