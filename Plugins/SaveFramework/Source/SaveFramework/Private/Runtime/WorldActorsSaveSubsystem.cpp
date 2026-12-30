#include "Runtime/WorldActorsSaveSubsystem.h"

#include "Engine/Level.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "SaveFrameworkLog.h"

namespace WorldActorsSavePrivate
{
	/** Same convention as the other placed things of the project (passages, terminals...). */
	static FName MakeKey(const AActor& Actor)
	{
		return FName(*UWorld::RemovePIEPrefix(Actor.GetPathName()));
	}
}

bool UWorldActorsSaveSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

// --- Lifetime -----------------------------------------------------------------------------------

void UWorldActorsSaveSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (RecordKey.IsNone() || !TrackedClass)
	{
		return;
	}

	LevelName = UWorld::RemovePIEPrefix(InWorld.GetOutermost()->GetName());
	// Subsystems begin play before the actors: only the placed ones are there.
	for (TActorIterator<AActor> It(&InWorld, TrackedClass); It; ++It)
	{
		Track(**It);
	}

	LevelAddedHandle = FWorldDelegates::LevelAddedToWorld.AddUObject(this, &UWorldActorsSaveSubsystem::HandleLevelAdded);
	SaveEntry.Start(*this, RecordKey);
}

void UWorldActorsSaveSubsystem::Deinitialize()
{
	FWorldDelegates::LevelAddedToWorld.Remove(LevelAddedHandle);
	SaveEntry.Stop();
	Super::Deinitialize();
}

void UWorldActorsSaveSubsystem::HandleLevelAdded(ULevel* Level, UWorld* World)
{
	if (!Level || World != GetWorld())
	{
		return;
	}
	// A copy: giving a state back may add actors to the level.
	const TArray<TObjectPtr<AActor>> Actors = Level->Actors;
	for (AActor* Actor : Actors)
	{
		if (IsValid(Actor) && Actor->IsA(TrackedClass))
		{
			Track(*Actor);
		}
	}
}

// --- Tracking -----------------------------------------------------------------------------------

bool UWorldActorsSaveSubsystem::IsPlaced(const AActor& Actor) const
{
	return Actor.IsNetStartupActor();
}

bool UWorldActorsSaveSubsystem::IsToRecreate(const AActor& Actor) const
{
	// Attached: someone is holding it, and saves it.
	return !IsPlaced(Actor) && !Actor.IsActorBeingDestroyed() && !Actor.GetAttachParentActor() && IsTracked(Actor) && !IsGone(Actor);
}

void UWorldActorsSaveSubsystem::Track(AActor& Actor)
{
	if (!IsPlaced(Actor) || !IsTracked(Actor))
	{
		return;
	}
	const FName Key = WorldActorsSavePrivate::MakeKey(Actor);
	Tracked.Add(Key, &Actor);
	Actor.OnEndPlay.AddUniqueDynamic(this, &UWorldActorsSaveSubsystem::HandleActorEndPlay);
	// Its sublevel was unloaded, or was not there when the save was applied.
	ApplyRemembered(Actor, Key);
}

void UWorldActorsSaveSubsystem::HandleActorEndPlay(AActor* Actor, EEndPlayReason::Type Reason)
{
	if (!Actor)
	{
		return;
	}
	const FName Key = WorldActorsSavePrivate::MakeKey(*Actor);
	if (Tracked.Remove(Key) == 0)
	{
		return;
	}
	if (Reason == EEndPlayReason::Destroyed || IsGone(*Actor))
	{
		Remembered.Gone.Add(Key);
		Remembered.Placed.Remove(Key);
	}
	else if (Reason == EEndPlayReason::RemovedFromWorld)
	{
		Remembered.Placed.Add(Key, Capture(*Actor, bSavePlacedTransform));
	}
}

void UWorldActorsSaveSubsystem::RemoveActor(AActor& Actor)
{
	Actor.Destroy();
}

// --- Save and load ------------------------------------------------------------------------------

FSavedWorldActor UWorldActorsSaveSubsystem::Capture(const AActor& Actor, bool bWithTransform) const
{
	FSavedWorldActor Saved;
	Saved.bHasTransform = bWithTransform;
	if (bWithTransform)
	{
		Saved.Transform = Actor.GetActorTransform();
	}
	Saved.State = CaptureActor(Actor);
	return Saved;
}

FInstancedStruct UWorldActorsSaveSubsystem::CaptureState_Implementation() const
{
	FWorldActorsSaveData Data;
	Data.Levels = OtherLevels;

	FSavedLevelActors& Level = Data.Levels.Add(LevelName, Remembered);
	for (const TPair<FName, TWeakObjectPtr<AActor>>& Pair : Tracked)
	{
		const AActor* Actor = Pair.Value.Get();
		if (!Actor || IsGone(*Actor))
		{
			Level.Gone.Add(Pair.Key);
			Level.Placed.Remove(Pair.Key);
			continue;
		}
		FSavedWorldActor Saved = Capture(*Actor, bSavePlacedTransform);
		if (Saved.bHasTransform || Saved.State.IsValid())
		{
			Level.Placed.Add(Pair.Key, MoveTemp(Saved));
		}
	}

	if (bRecreateSpawned)
	{
		for (TActorIterator<AActor> It(GetWorld(), TrackedClass); It; ++It)
		{
			if (IsToRecreate(**It))
			{
				FSavedWorldActor& Saved = Level.Spawned.Add_GetRef(Capture(**It, true));
				Saved.Class = It->GetClass();
			}
		}
	}
	return FInstancedStruct::Make(Data);
}

void UWorldActorsSaveSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FWorldActorsSaveData* Data = InState.GetPtr<FWorldActorsSaveData>();
	UWorld* World = GetWorld();
	if (!Data || !World)
	{
		return;
	}
	OtherLevels = Data->Levels;
	FSavedLevelActors Level;
	OtherLevels.RemoveAndCopyValue(LevelName, Level);

	// What was lying around belongs to the moment being left.
	if (bRecreateSpawned)
	{
		TArray<AActor*> Leftovers;
		for (TActorIterator<AActor> It(World, TrackedClass); It; ++It)
		{
			if (IsToRecreate(**It))
			{
				Leftovers.Add(*It);
			}
		}
		for (AActor* Leftover : Leftovers)
		{
			Leftover->Destroy();
		}
	}

	// Already missing from the running level: nothing can bring them back (see the class comment).
	Level.Gone.Append(Remembered.Gone);
	TArray<FSavedWorldActor> ToSpawn = MoveTemp(Level.Spawned);
	Level.Spawned.Reset();
	Remembered = MoveTemp(Level);

	TArray<TPair<FName, TWeakObjectPtr<AActor>>> Placed;
	for (const TPair<FName, TWeakObjectPtr<AActor>>& Pair : Tracked)
	{
		Placed.Emplace(Pair.Key, Pair.Value);
	}
	for (const TPair<FName, TWeakObjectPtr<AActor>>& Pair : Placed)
	{
		if (AActor* Actor = Pair.Value.Get())
		{
			ApplyRemembered(*Actor, Pair.Key);
		}
	}

	for (const FSavedWorldActor& Saved : ToSpawn)
	{
		UClass* Class = Saved.Class.LoadSynchronous();
		if (!Class)
		{
			UE_LOG(LogSaveFramework, Warning, TEXT("SaveFramework: '%s' of record '%s' no longer exists, skipped."), *Saved.Class.ToString(), *RecordKey.ToString());
			continue;
		}
		AActor* Actor = World->SpawnActorDeferred<AActor>(Class, Saved.Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Actor)
		{
			RestoreActor(*Actor, Saved.State);
			Actor->FinishSpawning(Saved.Transform);
		}
	}
	UE_LOG(LogSaveFramework, Log, TEXT("SaveFramework: '%s': %d placed, %d gone, %d recreated."), *RecordKey.ToString(),
		Remembered.Placed.Num(), Remembered.Gone.Num(), ToSpawn.Num());
}

void UWorldActorsSaveSubsystem::ApplyRemembered(AActor& Actor, FName Key)
{
	if (Remembered.Gone.Contains(Key))
	{
		RemoveActor(Actor);
		return;
	}
	if (const FSavedWorldActor* Saved = Remembered.Placed.Find(Key))
	{
		Apply(Actor, *Saved);
	}
}

void UWorldActorsSaveSubsystem::Apply(AActor& Actor, const FSavedWorldActor& Saved)
{
	if (Saved.bHasTransform && bSavePlacedTransform)
	{
		Actor.SetActorTransform(Saved.Transform, false, nullptr, ETeleportType::TeleportPhysics);
	}
	if (Saved.State.IsValid())
	{
		RestoreActor(Actor, Saved.State);
	}
}
