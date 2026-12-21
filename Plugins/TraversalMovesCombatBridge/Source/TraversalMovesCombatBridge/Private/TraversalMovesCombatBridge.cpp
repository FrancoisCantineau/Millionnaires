#include "TraversalMovesCombatBridge.h"

#include "TraversalMovesTags.h"

#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "FunctionLibrary/HealthLibrary.h"

bool UTraversalMovesCombatBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTraversalMovesCombatBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld))
	{
		LandingHandle = Bus->SubscribeNative(TraversalMovesTags::Event_Traversal_HardLanding, this,
			[this](const FEventContext& Context) { HandleHardLanding(Context); });
	}
}

void UTraversalMovesCombatBridge::Deinitialize()
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		Bus->Unsubscribe(TraversalMovesTags::Event_Traversal_HardLanding, LandingHandle);
	}
	Super::Deinitialize();
}

float UTraversalMovesCombatBridge::GetDamageForSpeed(float Speed) const
{
	if (Speed < ThresholdSpeed)
	{
		return 0.0f;
	}
	return FMath::Min(MaxDamage, DamageAtThreshold + (Speed - ThresholdSpeed) * DamagePerSpeed);
}

void UTraversalMovesCombatBridge::HandleHardLanding(const FEventContext& Context)
{
	AActor* Victim = Context.Instigator.Get() ? Context.Instigator.Get() : Context.Sender.Get();
	const float Damage = GetDamageForSpeed(Context.Magnitude);
	if (Victim && Damage > 0.0f)
	{
		UHealthLibrary::ModifyHealth(Victim, -Damage);
	}
}
