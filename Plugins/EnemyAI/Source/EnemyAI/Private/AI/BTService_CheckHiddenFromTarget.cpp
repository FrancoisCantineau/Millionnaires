// BTService_CheckHiddenFromTarget.cpp
#include "AI/BTService_CheckHiddenFromTarget.h"
#include "AIController.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "FunctionLibrary/VisibilityLibrary.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "DrawDebugHelpers.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarEnemyAIDebugVisibility(
	TEXT("enemyai.DebugVisibility"),
	0,
	TEXT("1: draws the target -> enemy visibility checks (red = seen, green = hidden)."),
	ECVF_Cheat);

UBTService_CheckHiddenFromTarget::UBTService_CheckHiddenFromTarget()
{
	NodeName = TEXT("Check Hidden From Target");
	Interval = 0.2f;
	RandomDeviation = 0.f;
 
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTService_CheckHiddenFromTarget, TargetActorKey), AActor::StaticClass());
	TargetCanSeeEnemyKey.AddBoolFilter(this, GET_MEMBER_NAME_CHECKED(UBTService_CheckHiddenFromTarget, TargetCanSeeEnemyKey));
}
 
void UBTService_CheckHiddenFromTarget::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
 
	AAIController* AIController = OwnerComp.GetAIOwner();
	APawn* ControlledPawn = AIController ? AIController->GetPawn() : nullptr;
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
 
	if (!ControlledPawn || !BB)
	{
		return;
	}
 
	AActor* TargetActor = Cast<AActor>(BB->GetValueAsObject(TargetActorKey.SelectedKeyName));
	if (!TargetActor)
	{
		return;
	}
 
	// V0: single watcher (TargetActor) wrapped in a 1-element array. If multiplayer needs
	// "hidden from ALL players" later, build the array from every player's Pawn instead — the
	// function call below never needs to change.
	const bool bCanSee = UVisibilityLibrary::CanAnyWatcherSeeActor({ TargetActor }, ControlledPawn, bRequireInView);
	BB->SetValueAsBool(TargetCanSeeEnemyKey.SelectedKeyName, bCanSee);
 
#if ENABLE_DRAW_DEBUG
	if (CVarEnemyAIDebugVisibility.GetValueOnGameThread() > 0)
	{
		DrawDebugLine(AIController->GetWorld(), TargetActor->GetActorLocation(), ControlledPawn->GetActorLocation(),
			bCanSee ? FColor::Red : FColor::Green, false, 0.25f, 0, 2.f);
	}
#endif
}