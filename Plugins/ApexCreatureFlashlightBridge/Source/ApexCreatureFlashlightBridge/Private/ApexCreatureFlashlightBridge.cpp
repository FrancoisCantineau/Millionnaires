#include "ApexCreatureFlashlightBridge.h"

#include "ApexCreatureSubsystem.h"
#include "ApexCreatureTags.h"
#include "Core/GameplayEventContext.h"
#include "Event/GameplayEventBus.h"
#include "FlashlightEquipmentComponent.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace ApexCreatureFlashlightBridgePrivate
{
	constexpr float UpdateInterval = 0.5f;
}

bool UApexCreatureFlashlightBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UApexCreatureFlashlightBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Apex = UApexCreatureSubsystem::Get(&InWorld);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld))
	{
		TWeakObjectPtr<UApexCreatureFlashlightBridge> WeakThis(this);
		TouchedHandle = Bus->SubscribeNative(ApexCreatureTags::Event_Apex_Touched, this, [WeakThis](const FEventContext& Context)
		{
			if (UApexCreatureFlashlightBridge* Self = WeakThis.Get())
			{
				Self->HandleTouched(Context);
			}
		});
	}
	InWorld.GetTimerManager().SetTimer(UpdateTimer, FTimerDelegate::CreateUObject(this, &UApexCreatureFlashlightBridge::Update),
		ApexCreatureFlashlightBridgePrivate::UpdateInterval, true);
}

void UApexCreatureFlashlightBridge::Deinitialize()
{
	Restore();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(UpdateTimer);
		if (UGameplayEventBus* Bus = UGameplayEventBus::Get(World); Bus && TouchedHandle.IsValid())
		{
			Bus->Unsubscribe(ApexCreatureTags::Event_Apex_Touched, TouchedHandle);
		}
	}
	TouchedHandle.Reset();
	Apex.Reset();
	Super::Deinitialize();
}

void UApexCreatureFlashlightBridge::Update()
{
	const float Presence = Apex.IsValid() ? Apex->GetPresence01() : 0.f;
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	UFlashlightEquipmentComponent* Flashlight = Player ? Player->FindComponentByClass<UFlashlightEquipmentComponent>() : nullptr;
	if (Boosted.Get() != Flashlight || Presence <= 0.f)
	{
		Restore();
	}
	if (!Flashlight || Presence <= 0.f)
	{
		return;
	}
	// A value that is not ours was just set (an upgrade...): it is the new base.
	const bool bNew = !Boosted.IsValid();
	if (bNew || !FMath::IsNearlyEqual(Flashlight->MaxIntensity, WrittenIntensity, 0.01f))
	{
		BaseIntensity = Flashlight->MaxIntensity;
	}
	if (bNew || !FMath::IsNearlyEqual(Flashlight->DrainRate, WrittenDrain, 0.0001f))
	{
		BaseDrain = Flashlight->DrainRate;
	}
	Boosted = Flashlight;
	WrittenIntensity = BaseIntensity * (1.f + BrightnessBoost * Presence);
	WrittenDrain = BaseDrain * (1.f + DrainBoost * Presence);
	Flashlight->MaxIntensity = WrittenIntensity;
	Flashlight->DrainRate = WrittenDrain;
	Flashlight->ApplyLightSettings();
}

void UApexCreatureFlashlightBridge::Restore()
{
	if (UFlashlightEquipmentComponent* Flashlight = Boosted.Get())
	{
		if (FMath::IsNearlyEqual(Flashlight->MaxIntensity, WrittenIntensity, 0.01f))
		{
			Flashlight->MaxIntensity = BaseIntensity;
		}
		if (FMath::IsNearlyEqual(Flashlight->DrainRate, WrittenDrain, 0.0001f))
		{
			Flashlight->DrainRate = BaseDrain;
		}
		Flashlight->ApplyLightSettings();
	}
	Boosted.Reset();
}

void UApexCreatureFlashlightBridge::HandleTouched(const FEventContext& Context)
{
	const AActor* Victim = Context.Instigator.Get();
	if (!Victim || Victim->GetWorld() != GetWorld())
	{
		return;
	}
	if (UFlashlightEquipmentComponent* Flashlight = Victim->FindComponentByClass<UFlashlightEquipmentComponent>())
	{
		Flashlight->RechargeBattery(-TouchBatteryLoss);
		Flashlight->Interfere(TouchFlickerSeconds, 0.9f);
	}
}
