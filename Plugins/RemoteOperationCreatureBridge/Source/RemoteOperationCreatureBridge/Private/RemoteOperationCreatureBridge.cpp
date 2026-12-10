#include "RemoteOperationCreatureBridge.h"

#include "CreatureComponent.h"
#include "RemoteOperableComponent.h"
#include "RemoteOperationSubsystem.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

bool URemoteOperationCreatureBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void URemoteOperationCreatureBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(Timer, this, &URemoteOperationCreatureBridge::Check, Interval, true);
}

void URemoteOperationCreatureBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::Deinitialize();
}

void URemoteOperationCreatureBridge::Check()
{
	UWorld* World = GetWorld();
	URemoteOperationSubsystem* Remote = URemoteOperationSubsystem::Get(World);
	if (!World || !Remote || DamagePerSecond <= 0.0f)
	{
		return;
	}

	TArray<URemoteOperableComponent*> Targets;
	for (URemoteOperableComponent* Machine : Remote->GetMachines())
	{
		const ERemoteMachineState State = Machine->GetState();
		if (State == ERemoteMachineState::Linked || (bHitIdleMachines && State != ERemoteMachineState::Destroyed))
		{
			Targets.Add(Machine);
		}
	}
	if (Targets.Num() == 0)
	{
		return;
	}

	const float RadiusSq = FMath::Square(ContactRadius);
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		APawn* Creature = *It;
		if (!IsValid(Creature) || !UCreatureComponent::FindCreatureComponent(Creature))
		{
			continue;
		}
		for (URemoteOperableComponent* Machine : Targets)
		{
			const AActor* MachineActor = Machine->GetOwner();
			if (MachineActor && FVector::DistSquared(MachineActor->GetActorLocation(), Creature->GetActorLocation()) <= RadiusSq)
			{
				Machine->ApplyHit(DamagePerSecond * Interval, Creature);
			}
		}
	}
}
