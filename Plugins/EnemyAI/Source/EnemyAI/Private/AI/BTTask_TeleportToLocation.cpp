// BTTask_TeleportToLocation.cpp
#include "AI/BTTask_TeleportToLocation.h"
#include "EnemyAIModule.h"
#include "FunctionLibrary/VisibilityLibrary.h"

#include "AIController.h"
#include "AITypes.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "NavigationSystem.h"
#include "BehaviorTree/BehaviorTreeComponent.h"

UBTTask_TeleportToLocation::UBTTask_TeleportToLocation()
{
	NodeName = TEXT("Teleport To Location");
	LocationKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_TeleportToLocation, LocationKey));
	LocationKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_TeleportToLocation, LocationKey), AActor::StaticClass());
	WatcherKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_TeleportToLocation, WatcherKey), AActor::StaticClass());
	WatcherKey.AllowNoneAsValue(true);
}

void UBTTask_TeleportToLocation::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	if (const UBlackboardData* BBAsset = GetBlackboardAsset())
	{
		LocationKey.ResolveSelectedKey(*BBAsset);
		WatcherKey.ResolveSelectedKey(*BBAsset);
	}
}

EBTNodeResult::Type UBTTask_TeleportToLocation::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	APawn* Pawn = AIController ? AIController->GetPawn() : nullptr;
	const UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	if (!Pawn || !BB)
	{
		return EBTNodeResult::Failed;
	}

	FVector Destination;
	if (LocationKey.SelectedKeyType == UBlackboardKeyType_Object::StaticClass())
	{
		const AActor* Actor = Cast<AActor>(BB->GetValueAsObject(LocationKey.SelectedKeyName));
		if (!Actor)
		{
			return EBTNodeResult::Failed;
		}
		Destination = Actor->GetActorLocation();
	}
	else
	{
		Destination = BB->GetValueAsVector(LocationKey.SelectedKeyName);
		if (!FAISystem::IsValidLocation(Destination))
		{
			return EBTNodeResult::Failed;
		}
	}

	if (bProjectToNavMesh)
	{
		UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Pawn->GetWorld());
		FNavLocation NavLocation;
		if (!NavSys || !NavSys->ProjectPointToNavigation(Destination, NavLocation, FVector(100.0f, 100.0f, 250.0f)))
		{
			return EBTNodeResult::Failed;
		}
		Destination = NavLocation.Location;
	}

	// Feet on the navmesh, capsule centre above it.
	if (const ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		Destination.Z += Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}

	AActor* Watcher = WatcherKey.SelectedKeyName.IsNone() ? nullptr : Cast<AActor>(BB->GetValueAsObject(WatcherKey.SelectedKeyName));
	if (Watcher && bRequireUnseen)
	{
		const TArray<float> Heights = { -40.0f, 40.0f };
		if (UVisibilityLibrary::CanAnyWatcherSeeActor({ Watcher }, Pawn, true)
			|| UVisibilityLibrary::CanWatcherSeeLocation(Watcher, Destination, Heights, Pawn, true))
		{
			return EBTNodeResult::Failed;
		}
	}

	FRotator Rotation = Pawn->GetActorRotation();
	if (Watcher && bFaceWatcher)
	{
		Rotation.Yaw = (Watcher->GetActorLocation() - Destination).Rotation().Yaw;
	}

	if (!Pawn->TeleportTo(Destination, Rotation))
	{
		UE_LOG(LogEnemyAI, Verbose, TEXT("%s: teleport to %s refused (blocked)."), *Pawn->GetName(), *Destination.ToString());
		return EBTNodeResult::Failed;
	}
	AIController->StopMovement();
	return EBTNodeResult::Succeeded;
}

#if WITH_EDITOR
FString UBTTask_TeleportToLocation::GetStaticDescription() const
{
	return FString::Printf(TEXT("Teleport to %s%s"), *LocationKey.SelectedKeyName.ToString(),
		bRequireUnseen ? TEXT(" (only if unseen)") : TEXT(""));
}
#endif
