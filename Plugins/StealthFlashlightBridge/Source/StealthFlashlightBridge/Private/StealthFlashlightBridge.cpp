#include "StealthFlashlightBridge.h"

#include "Engine/World.h"
#include "FlashlightEquipmentComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "StealthComponent.h"
#include "TimerManager.h"

bool UStealthFlashlightBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UStealthFlashlightBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(Timer, FTimerDelegate::CreateUObject(this, &UStealthFlashlightBridge::Update), 0.2f, true);
}

void UStealthFlashlightBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::Deinitialize();
}

void UStealthFlashlightBridge::Update() const
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	UStealthComponent* Stealth = UStealthComponent::Find(Player);
	const UFlashlightEquipmentComponent* Lamp = Player ? Player->FindComponentByClass<UFlashlightEquipmentComponent>() : nullptr;
	if (Stealth && Lamp)
	{
		Stealth->SetGlow(TEXT("Flashlight"), Lamp->IsDimmed() ? GetDefault<UStealthFlashlightSettings>()->DimmedGlow : 1.f);
	}
}
