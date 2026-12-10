#include "AI/CreatureBTNodes.h"
#include "CreaturePerceptionLibrary.h"
#include "LightSenseLibrary.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Pawn.h"

namespace CreatureBT
{
	APawn* GetPawn(const UBehaviorTreeComponent& OwnerComp)
	{
		const AAIController* AI = OwnerComp.GetAIOwner();
		return AI ? AI->GetPawn() : nullptr;
	}
}

// --- Is Lit ----------------------------------------------------------------------------------

UBTDecorator_IsLit::UBTDecorator_IsLit()
{
	NodeName = TEXT("Is Lit");
	bNotifyTick = true;
	bNotifyBecomeRelevant = true;
	bAllowAbortNone = true;
	bAllowAbortLowerPri = true;
	bAllowAbortChildNodes = true;
}

uint16 UBTDecorator_IsLit::GetInstanceMemorySize() const
{
	return sizeof(FMemory);
}

bool UBTDecorator_IsLit::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	APawn* Pawn = CreatureBT::GetPawn(OwnerComp);
	return Pawn && ULightSenseLibrary::GetActorIlluminance(Pawn, Pawn) >= MinIlluminance;
}

void UBTDecorator_IsLit::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	FMemory* Memory = reinterpret_cast<FMemory*>(NodeMemory);
	Memory->Timer = 0.0f;
	Memory->bLastValue = CalculateRawConditionValue(OwnerComp, NodeMemory);
}

void UBTDecorator_IsLit::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	FMemory* Memory = reinterpret_cast<FMemory*>(NodeMemory);
	Memory->Timer += DeltaSeconds;
	if (Memory->Timer < Interval)
	{
		return;
	}
	Memory->Timer = 0.0f;
	const bool bValue = CalculateRawConditionValue(OwnerComp, NodeMemory);
	if (bValue != Memory->bLastValue)
	{
		Memory->bLastValue = bValue;
		ConditionalFlowAbort(OwnerComp, EBTDecoratorAbortRequest::ConditionResultChanged);
	}
}

#if WITH_EDITOR
FString UBTDecorator_IsLit::GetStaticDescription() const
{
	return FString::Printf(TEXT("%s: light on pawn >= %.2f lux"), *Super::GetStaticDescription(), MinIlluminance);
}
#endif

// --- Is Seen By Player -----------------------------------------------------------------------

UBTDecorator_IsSeenByPlayer::UBTDecorator_IsSeenByPlayer()
{
	NodeName = TEXT("Is Seen By Player");
	bNotifyTick = true;
	bNotifyBecomeRelevant = true;
	bAllowAbortNone = true;
	bAllowAbortLowerPri = true;
	bAllowAbortChildNodes = true;
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTDecorator_IsSeenByPlayer, TargetActorKey), AActor::StaticClass());
}

uint16 UBTDecorator_IsSeenByPlayer::GetInstanceMemorySize() const
{
	return sizeof(FMemory);
}

bool UBTDecorator_IsSeenByPlayer::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	APawn* Pawn = CreatureBT::GetPawn(OwnerComp);
	const UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	AActor* Player = BB ? Cast<AActor>(BB->GetValueAsObject(TargetActorKey.SelectedKeyName)) : nullptr;
	return Pawn && Player && UCreaturePerceptionLibrary::IsCreatureSeenByPlayer(Pawn, Player, Senses);
}

void UBTDecorator_IsSeenByPlayer::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	FMemory* Memory = reinterpret_cast<FMemory*>(NodeMemory);
	Memory->Timer = 0.0f;
	Memory->bLastValue = CalculateRawConditionValue(OwnerComp, NodeMemory);
}

void UBTDecorator_IsSeenByPlayer::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	FMemory* Memory = reinterpret_cast<FMemory*>(NodeMemory);
	Memory->Timer += DeltaSeconds;
	if (Memory->Timer < Interval)
	{
		return;
	}
	Memory->Timer = 0.0f;
	const bool bValue = CalculateRawConditionValue(OwnerComp, NodeMemory);
	if (bValue != Memory->bLastValue)
	{
		Memory->bLastValue = bValue;
		ConditionalFlowAbort(OwnerComp, EBTDecoratorAbortRequest::ConditionResultChanged);
	}
}

#if WITH_EDITOR
FString UBTDecorator_IsSeenByPlayer::GetStaticDescription() const
{
	return FString::Printf(TEXT("%s: %s sees the pawn"), *Super::GetStaticDescription(), *TargetActorKey.SelectedKeyName.ToString());
}
#endif

// --- Find Shadow Spot ------------------------------------------------------------------------

UBTTask_FindShadowSpot::UBTTask_FindShadowSpot()
{
	NodeName = TEXT("Find Shadow Spot");
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_FindShadowSpot, TargetActorKey), AActor::StaticClass());
	ResultKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_FindShadowSpot, ResultKey));
	Query.WeightBehind = 2.0f;
}

EBTNodeResult::Type UBTTask_FindShadowSpot::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	APawn* Pawn = CreatureBT::GetPawn(OwnerComp);
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	AActor* Player = BB ? Cast<AActor>(BB->GetValueAsObject(TargetActorKey.SelectedKeyName)) : nullptr;
	if (!Pawn || !BB || !Player)
	{
		return EBTNodeResult::Failed;
	}

	FCreatureSpotQuery Local = Query;
	Local.Viewer = Player;
	Local.Querier = Pawn;
	Local.Center = bAroundSelf ? Pawn->GetActorLocation() : Player->GetActorLocation();

	FCreatureSpot Spot;
	if (!UCreatureSpotFinder::FindSpot(Pawn, Local, Spot))
	{
		return EBTNodeResult::Failed;
	}
	BB->SetValueAsVector(ResultKey.SelectedKeyName, Spot.Location);
	return EBTNodeResult::Succeeded;
}

#if WITH_EDITOR
FString UBTTask_FindShadowSpot::GetStaticDescription() const
{
	return FString::Printf(TEXT("Shadow spot %.0f-%.0f cm around %s -> %s"), Query.MinDistance, Query.MaxDistance,
		bAroundSelf ? TEXT("self") : *TargetActorKey.SelectedKeyName.ToString(), *ResultKey.SelectedKeyName.ToString());
}
#endif
