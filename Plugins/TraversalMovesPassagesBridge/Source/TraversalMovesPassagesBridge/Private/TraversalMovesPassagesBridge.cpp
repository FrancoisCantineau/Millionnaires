#include "TraversalMovesPassagesBridge.h"

#include "PassageCrawlComponent.h"
#include "TraversalMovesComponent.h"
#include "TraversalMovesSubsystem.h"
#include "TraversalMovesTags.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"

bool UTraversalMovesPassagesBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTraversalMovesPassagesBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (UTraversalMovesSubsystem* Moves = UTraversalMovesSubsystem::Get(&InWorld))
	{
		Moves->AddMoveFilter(this, [](const UTraversalMovesComponent& Component, const FGameplayTag& Move)
		{
			// Prone is handled by the crawl component's gate (start / stop only), so a prone body
			// may crawl into a duct and stay down.
			if (Move.MatchesTag(TraversalMovesTags::Move_Prone))
			{
				return true;
			}
			const AActor* Owner = Component.GetOwner();
			const UPassageCrawlComponent* Crawl = Owner ? Owner->FindComponentByClass<UPassageCrawlComponent>() : nullptr;
			return !Crawl || !Crawl->IsCrawling();
		});
	}

	SpawnHandle = InWorld.AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &UTraversalMovesPassagesBridge::HandleActorSpawned));
	for (TActorIterator<ACharacter> It(&InWorld); It; ++It)
	{
		BlockProneInDucts(*It);
	}
}

void UTraversalMovesPassagesBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->RemoveOnActorSpawnedHandler(SpawnHandle);
		if (UTraversalMovesSubsystem* Moves = UTraversalMovesSubsystem::Get(World))
		{
			Moves->RemoveMoveFilters(this);
		}
	}
	SpawnHandle.Reset();
	Super::Deinitialize();
}

void UTraversalMovesPassagesBridge::HandleActorSpawned(AActor* Actor)
{
	BlockProneInDucts(Actor);
}

void UTraversalMovesPassagesBridge::BlockProneInDucts(AActor* Actor)
{
	UPassageCrawlComponent* Crawl = Actor ? Actor->FindComponentByClass<UPassageCrawlComponent>() : nullptr;
	if (Crawl && Actor->FindComponentByClass<UTraversalMovesComponent>())
	{
		Crawl->BlockedActions.AddTag(TraversalMovesTags::Move_Prone);
	}
}
