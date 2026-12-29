#include "CrewRescueDirector.h"

#include "CrewRescueLog.h"
#include "HAL/IConsoleManager.h"
#include "CrewRescueSite.h"
#include "CrewRescueSubsystem.h"
#include "CrewRescueTags.h"
#include "CrewRoster.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameplayTagContainer.h"
#include "ItemDefinition.h"
#include "LockableInterface.h"
#include "RecruitableCrewComponent.h"
#include "TimerManager.h"

namespace CrewRescueDirectorPrivate
{
	FName MakeActorId(const AActor* Actor)
	{
		return Actor ? FName(*UWorld::RemovePIEPrefix(Actor->GetPathName())) : NAME_None;
	}
}

ACrewRescueDirector::ACrewRescueDirector()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACrewRescueDirector::BeginPlay()
{
	Super::BeginPlay();
	Stream = Seed != 0 ? FRandomStream(Seed) : FRandomStream(FMath::Rand());
	if (UCrewRescueSubsystem* Crew = GetCrewSubsystem())
	{
		RestoredHandle = Crew->OnRestored.AddUObject(this, &ACrewRescueDirector::PlaceCrewSoon);
	}
	// Loot containers and doors have run their BeginPlay (and loaded their state) by then.
	PlaceCrewSoon();
}

void ACrewRescueDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UCrewRescueSubsystem* Crew = GetCrewSubsystem())
	{
		Crew->OnRestored.Remove(RestoredHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void ACrewRescueDirector::PlaceCrewSoon()
{
	GetWorldTimerManager().SetTimerForNextTick(this, &ACrewRescueDirector::PlaceCrew);
}

void ACrewRescueDirector::FinishArrivals(UCrewRescueSubsystem& Crew)
{
	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	for (const FCrewRosterEntry& Entry : Roster->Entries)
	{
		if (Bus && Crew.IsRecruited(Entry.CrewId) && Crew.MarkArrived(Entry.CrewId))
		{
			FEventContext Context = FEventContext::Make(CrewRescueTags::Event_Crew_Arrived, this);
			Context.Payload = Entry.Profile.LoadSynchronous();
			Bus->Broadcast(Context.EventTag, Context);
		}
	}
}

UCrewRescueSubsystem* ACrewRescueDirector::GetCrewSubsystem() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UCrewRescueSubsystem>() : nullptr;
}

TArray<ACrewRescueSite*> ACrewRescueDirector::GetSites() const
{
	TArray<ACrewRescueSite*> Sites;
	for (TActorIterator<ACrewRescueSite> It(GetWorld()); It; ++It)
	{
		Sites.Add(*It);
	}
	// Stable order so a seed gives the same layout.
	Sites.Sort([](const ACrewRescueSite& A, const ACrewRescueSite& B)
	{
		return A.GetSiteId().LexicalLess(B.GetSiteId());
	});
	return Sites;
}

const FCrewRosterEntry* ACrewRescueDirector::FindEntry(FName CrewId) const
{
	if (!Roster)
	{
		return nullptr;
	}
	return Roster->Entries.FindByPredicate([CrewId](const FCrewRosterEntry& Entry) { return Entry.CrewId == CrewId; });
}

TArray<APawn*> ACrewRescueDirector::GetSpawnedCrew() const
{
	TArray<APawn*> Result;
	for (APawn* Pawn : Spawned)
	{
		if (IsValid(Pawn))
		{
			Result.Add(Pawn);
		}
	}
	return Result;
}

void ACrewRescueDirector::PlaceCrew()
{
	UCrewRescueSubsystem* Crew = GetCrewSubsystem();
	if (!Crew || !Roster)
	{
		UE_LOG(LogCrewRescue, Warning, TEXT("%s: no roster or no CrewRescue subsystem, nobody placed."), *GetName());
		return;
	}
	for (APawn* Pawn : Spawned)
	{
		if (IsValid(Pawn))
		{
			Pawn->Destroy();
		}
	}
	Spawned.Reset();
	FinishArrivals(*Crew);

	const TArray<ACrewRescueSite*> Sites = GetSites();
	if (Sites.Num() == 0)
	{
		return;
	}

	// Has this level already been laid out in this run?
	bool bHasLayout = false;
	for (const ACrewRescueSite* Site : Sites)
	{
		for (const FCrewRosterEntry& Entry : Roster->Entries)
		{
			bHasLayout |= Crew->GetAssignedSite(Entry.CrewId) == Site->GetSiteId();
		}
	}
	if (!bHasLayout)
	{
		ChooseAssignments(*Crew, Sites);
	}

	for (ACrewRescueSite* Site : Sites)
	{
		Site->Occupant = nullptr;
		const FCrewRosterEntry* Placed = nullptr;
		for (const FCrewRosterEntry& Entry : Roster->Entries)
		{
			if (Crew->GetAssignedSite(Entry.CrewId) == Site->GetSiteId())
			{
				Placed = &Entry;
				break;
			}
		}

		AActor* Door = Site->RoomDoor.Get();
		if (!Placed || Crew->IsRecruited(Placed->CrewId) || Crew->IsTaken(Placed->CrewId))
		{
			if (!Placed && Door && Site->bUnlockRoomWhenUnused)
			{
				ILockableInterface::SetObjectLocked(Door, false, nullptr);
			}
			continue;
		}

		Site->Occupant = SpawnAtSite(*Placed, *Site);
		if (Site->Occupant)
		{
			Spawned.Add(Site->Occupant);
			// A found crewmate's room may already have been opened: keep the door as saved then.
			if (Door && Site->bLockRoomWhenOccupied && !Crew->IsFound(Placed->CrewId))
			{
				ILockableInterface::SetObjectLocked(Door, true, nullptr);
			}
			PlaceKey(*Crew, *Site);
		}
	}
}

void ACrewRescueDirector::ChooseAssignments(UCrewRescueSubsystem& Crew, const TArray<ACrewRescueSite*>& Sites)
{
	TArray<const FCrewRosterEntry*> Candidates;
	for (const FCrewRosterEntry& Entry : Roster->Entries)
	{
		if (!Entry.CrewId.IsNone() && Entry.Weight > 0.f && !Entry.PawnClass.IsNull()
			&& !Crew.IsRecruited(Entry.CrewId) && !Crew.IsTaken(Entry.CrewId) && Crew.GetAssignedSite(Entry.CrewId).IsNone())
		{
			Candidates.Add(&Entry);
		}
	}

	const int32 Wanted = Stream.RandRange(FMath::Min(Roster->LostPerRun.X, Roster->LostPerRun.Y), FMath::Max(Roster->LostPerRun.X, Roster->LostPerRun.Y));
	TArray<ACrewRescueSite*> FreeSites = Sites;

	for (int32 Placed = 0; Placed < Wanted && Candidates.Num() > 0 && FreeSites.Num() > 0; )
	{
		// Weighted pick of a crewmate.
		float Total = 0.f;
		for (const FCrewRosterEntry* Entry : Candidates)
		{
			Total += Entry->Weight;
		}
		float Roll = Stream.FRandRange(0.f, Total);
		int32 Index = Candidates.Num() - 1;
		for (int32 i = 0; i < Candidates.Num(); ++i)
		{
			Roll -= Candidates[i]->Weight;
			if (Roll <= 0.f)
			{
				Index = i;
				break;
			}
		}
		const FCrewRosterEntry* Entry = Candidates[Index];
		Candidates.RemoveAt(Index);

		TArray<int32> Compatible;
		for (int32 i = 0; i < FreeSites.Num(); ++i)
		{
			if (FreeSites[i]->SiteTags.HasAll(Entry->RequiredSiteTags))
			{
				Compatible.Add(i);
			}
		}
		if (Compatible.Num() == 0)
		{
			continue;
		}
		const int32 SiteIndex = Compatible[Stream.RandRange(0, Compatible.Num() - 1)];
		Crew.AssignSite(Entry->CrewId, FreeSites[SiteIndex]->GetSiteId());
		UE_LOG(LogCrewRescue, Log, TEXT("Lost crewmate %s placed at %s."), *Entry->CrewId.ToString(), *FreeSites[SiteIndex]->GetSiteId().ToString());
		FreeSites.RemoveAt(SiteIndex);
		++Placed;
	}
}

APawn* ACrewRescueDirector::SpawnAtSite(const FCrewRosterEntry& Entry, ACrewRescueSite& Site)
{
	UClass* PawnClass = Entry.PawnClass.LoadSynchronous();
	if (!PawnClass)
	{
		UE_LOG(LogCrewRescue, Warning, TEXT("Crewmate %s has no pawn class."), *Entry.CrewId.ToString());
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	APawn* Pawn = GetWorld()->SpawnActor<APawn>(PawnClass, Site.GetActorTransform(), Params);
	if (!Pawn)
	{
		return nullptr;
	}
	if (!Pawn->Controller)
	{
		Pawn->SpawnDefaultController();
	}
	if (URecruitableCrewComponent* Recruitable = Pawn->FindComponentByClass<URecruitableCrewComponent>())
	{
		Recruitable->ConfigurePlacement(Entry.CrewId, Site.RoomDoor.Get(), Entry.Profile.LoadSynchronous());
	}
	else
	{
		UE_LOG(LogCrewRescue, Warning, TEXT("%s has no RecruitableCrewComponent: it cannot be hired."), *GetNameSafe(PawnClass));
	}
	return Pawn;
}

void ACrewRescueDirector::PlaceKey(UCrewRescueSubsystem& Crew, ACrewRescueSite& Site)
{
	if (!Site.KeyItem || !Crew.GetKeyContainer(Site.GetSiteId()).IsNone())
	{
		return; // No key for this room, or already hidden this run (the container saved it).
	}
	const TArray<AActor*> Containers = Site.GatherKeyContainers();
	if (Containers.Num() == 0)
	{
		UE_LOG(LogCrewRescue, Warning, TEXT("Site %s has a key but no container to hide it in."), *Site.GetSiteId().ToString());
		return;
	}
	AActor* Container = Containers[Stream.RandRange(0, Containers.Num() - 1)];

	UGameInstance* GI = GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	const FGameplayTag InjectTag = FGameplayTag::RequestGameplayTag(TEXT("Event.Loot.InjectItem"), false);
	if (!Bus || !InjectTag.IsValid())
	{
		UE_LOG(LogCrewRescue, Warning, TEXT("No loot system listening (Event.Loot.InjectItem): key for %s not hidden."), *Site.GetSiteId().ToString());
		return;
	}
	FEventContext Context = FEventContext::Make(InjectTag, Container, this);
	Context.Payload = Site.KeyItem;
	Bus->Broadcast(InjectTag, Context);
	Crew.SetKeyContainer(Site.GetSiteId(), CrewRescueDirectorPrivate::MakeActorId(Container));
	UE_LOG(LogCrewRescue, Log, TEXT("Key of %s hidden in %s."), *Site.GetSiteId().ToString(), *Container->GetName());
}

// --- Console ----------------------------------------------------------------------------------

static FAutoConsoleCommandWithWorldAndArgs GCrewListCommand(
	TEXT("rescue.list"),
	TEXT("Lists the lost crewmates of this run: site, found, recruited, key container."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		const UCrewRescueSubsystem* Crew = GI ? GI->GetSubsystem<UCrewRescueSubsystem>() : nullptr;
		if (!Crew)
		{
			return;
		}
		for (TActorIterator<ACrewRescueDirector> It(World); It; ++It)
		{
			if (!It->Roster)
			{
				continue;
			}
			for (const FCrewRosterEntry& Entry : It->Roster->Entries)
			{
				const FName Site = Crew->GetAssignedSite(Entry.CrewId);
				UE_LOG(LogCrewRescue, Display, TEXT("%s: site=%s found=%d recruited=%d key=%s"),
					*Entry.CrewId.ToString(), *Site.ToString(), Crew->IsFound(Entry.CrewId) ? 1 : 0,
					Crew->IsRecruited(Entry.CrewId) ? 1 : 0, *Crew->GetKeyContainer(Site).ToString());
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GCrewResetCommand(
	TEXT("rescue.reset"),
	TEXT("rescue.reset [all]: forgets this run's placements (and the hired crew with 'all'), then places again."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		UCrewRescueSubsystem* Crew = GI ? GI->GetSubsystem<UCrewRescueSubsystem>() : nullptr;
		if (!Crew)
		{
			return;
		}
		Crew->ResetRun(Args.Num() > 0 && Args[0].Equals(TEXT("all"), ESearchCase::IgnoreCase));
		for (TActorIterator<ACrewRescueDirector> It(World); It; ++It)
		{
			It->PlaceCrew();
		}
	}));
