#include "ZeroGravityCreatureBridge.h"

#include "ZeroGravityCreatureTags.h"
#include "ZeroGravityMovementComponent.h"
#include "ZeroGravityTags.h"

#include "CreatureBrainComponent.h"
#include "Director/CreatureDirectorSubsystem.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

bool UZeroGravityCreatureBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UZeroGravityCreatureBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld))
	{
		WeightlessHandle = Bus->SubscribeNative(ZeroGravityTags::Event_Gravity_Body_Weightless, this,
			[this](const FEventContext& Context) { HandleBodyEvent(Context); });
		GroundedHandle = Bus->SubscribeNative(ZeroGravityTags::Event_Gravity_Body_Grounded, this,
			[this](const FEventContext& Context) { HandleBodyEvent(Context); });
	}

	// Creatures spawned or possessed after their body event: catch up.
	InWorld.GetTimerManager().SetTimer(SyncTimer, FTimerDelegate::CreateUObject(this, &UZeroGravityCreatureBridge::SyncAll), 1.0f, true);
}

void UZeroGravityCreatureBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SyncTimer);
		if (UGameplayEventBus* Bus = UGameplayEventBus::Get(World))
		{
			Bus->Unsubscribe(ZeroGravityTags::Event_Gravity_Body_Weightless, WeightlessHandle);
			Bus->Unsubscribe(ZeroGravityTags::Event_Gravity_Body_Grounded, GroundedHandle);
		}
	}
	Super::Deinitialize();
}

void UZeroGravityCreatureBridge::HandleBodyEvent(const FEventContext& Context)
{
	const APawn* Pawn = Cast<APawn>(Context.Sender.Get());
	const AController* Controller = Pawn ? Pawn->GetController() : nullptr;
	if (UCreatureBrainComponent* Brain = Controller ? Controller->FindComponentByClass<UCreatureBrainComponent>() : nullptr)
	{
		SyncBrain(Brain);
	}
}

void UZeroGravityCreatureBridge::SyncAll()
{
	const UWorld* World = GetWorld();
	const UCreatureDirectorSubsystem* Director = World ? World->GetSubsystem<UCreatureDirectorSubsystem>() : nullptr;
	if (!Director)
	{
		return;
	}
	for (UCreatureBrainComponent* Brain : Director->GetBrains())
	{
		SyncBrain(Brain);
	}
}

void UZeroGravityCreatureBridge::SyncBrain(UCreatureBrainComponent* Brain)
{
	const APawn* Pawn = Brain ? Brain->GetPawn() : nullptr;
	const UZeroGravityMovementComponent* Body = Pawn ? Pawn->FindComponentByClass<UZeroGravityMovementComponent>() : nullptr;
	if (!Brain)
	{
		return;
	}

	const bool bWeightless = Body && Body->IsWeightless();
	const bool bAdrift = Body && Body->IsFloating();

	if (bWeightless) { Brain->AddStateTag(ZeroGravityCreatureTags::State_Weightless); }
	else { Brain->RemoveStateTag(ZeroGravityCreatureTags::State_Weightless); }

	if (bAdrift) { Brain->AddStateTag(ZeroGravityCreatureTags::State_Adrift); }
	else { Brain->RemoveStateTag(ZeroGravityCreatureTags::State_Adrift); }
}
