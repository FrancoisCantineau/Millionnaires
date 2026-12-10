#include "ZeroGravityCombatBridge.h"

#include "ZeroGravityTags.h"

#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "FunctionLibrary/HealthLibrary.h"

bool UZeroGravityCombatBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UZeroGravityCombatBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld))
	{
		ImpactHandle = Bus->SubscribeNative(ZeroGravityTags::Event_Gravity_Impact, this,
			[this](const FEventContext& Context) { HandleImpact(Context); });
	}
}

void UZeroGravityCombatBridge::Deinitialize()
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		Bus->Unsubscribe(ZeroGravityTags::Event_Gravity_Impact, ImpactHandle);
	}
	Super::Deinitialize();
}

float UZeroGravityCombatBridge::GetDamageForSpeed(float Speed) const
{
	if (Speed < ThresholdSpeed)
	{
		return 0.0f;
	}
	return FMath::Min(MaxDamage, DamageAtThreshold + (Speed - ThresholdSpeed) * DamagePerSpeed);
}

void UZeroGravityCombatBridge::HandleImpact(const FEventContext& Context)
{
	AActor* Victim = Context.Instigator.Get() ? Context.Instigator.Get() : Context.Sender.Get();
	const float Damage = GetDamageForSpeed(Context.Magnitude);
	if (Victim && Damage > 0.0f)
	{
		UHealthLibrary::ModifyHealth(Victim, -Damage);
	}
}
