#include "GrowthTorchComponent.h"

#include "GrowthStageComponent.h"
#include "Interfaces/ForwardedInputFilter.h"
#include "OrganicGrowthTags.h"

#include "Event/GameplayEventBus.h"

#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "StructUtils/InstancedStruct.h"

UGrowthTorchComponent::FOnTorchTouchedNative UGrowthTorchComponent::OnTorchTouchedNative;

UGrowthTorchComponent::UGrowthTorchComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	InputTag = OrganicGrowthTags::Action_Growth_Torch;
}

void UGrowthTorchComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	if (!Tag.IsValid() || Tag != InputTag)
	{
		return;
	}
	const bool bHeld = TriggerEvent == ETriggerEvent::Started || TriggerEvent == ETriggerEvent::Triggered || TriggerEvent == ETriggerEvent::Ongoing;
	if (bHeld)
	{
		StartBurning();
	}
	else
	{
		StopBurning();
	}
}

void UGrowthTorchComponent::StartBurning()
{
	if (bBurning)
	{
		return;
	}
	if (!bInfiniteFuel && Fuel <= 0.f)
	{
		ForwardedInput::NotifyHoldEnded(GetOwner(), InputTag);
		Publish(OrganicGrowthTags::Event_Growth_Torch_Empty);
		return;
	}
	bBurning = true;
	SetComponentTickEnabled(true);
	OnTorchChanged.Broadcast(true);
	Publish(OrganicGrowthTags::Event_Growth_Torch_Started);
}

void UGrowthTorchComponent::StopBurning()
{
	if (!bBurning)
	{
		return;
	}
	bBurning = false;
	SetComponentTickEnabled(false);
	OnTorchChanged.Broadcast(false);
	ForwardedInput::NotifyHoldEnded(GetOwner(), InputTag);
	Publish(OrganicGrowthTags::Event_Growth_Torch_Stopped);
}

float UGrowthTorchComponent::AddFuel(float Seconds)
{
	const float Before = Fuel;
	Fuel = FMath::Clamp(Fuel + FMath::Max(0.f, Seconds), 0.f, MaxFuel);
	OnFuelChanged.Broadcast(GetFuel01());
	return Fuel - Before;
}

void UGrowthTorchComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bBurning)
	{
		SetComponentTickEnabled(false);
		return;
	}
	if (!bInfiniteFuel)
	{
		Fuel = FMath::Max(0.f, Fuel - DeltaTime);
		OnFuelChanged.Broadcast(GetFuel01());
	}
	BurnInFront(DeltaTime);
	if (!bInfiniteFuel && Fuel <= 0.f)
	{
		StopBurning();
		Publish(OrganicGrowthTags::Event_Growth_Torch_Empty);
	}
}

void UGrowthTorchComponent::BurnInFront(float DeltaTime)
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World || BurnPerSecond <= 0.f)
	{
		return;
	}
	FVector EyeLocation;
	FRotator EyeRotation;
	Owner->GetActorEyesViewPoint(EyeLocation, EyeRotation);
	const FVector End = EyeLocation + EyeRotation.Vector() * Range;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GrowthTorch), false, Owner);
	TArray<FHitResult> Hits;
	World->SweepMultiByChannel(Hits, EyeLocation, End, FQuat::Identity, TraceChannel, FCollisionShape::MakeSphere(Radius), Params);

	// One dose per growth actor per frame, whatever the number of its components hit.
	TSet<AActor*> Burnt;
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!HitActor || Burnt.Contains(HitActor))
		{
			continue;
		}
		Burnt.Add(HitActor);
		TArray<UGrowthStageComponent*> GrowthComponents;
		HitActor->GetComponents<UGrowthStageComponent>(GrowthComponents);
		for (UGrowthStageComponent* Growth : GrowthComponents)
		{
			Growth->ApplyGrowthDamage(BurnPerSecond * DeltaTime, OrganicGrowthTags::Growth_Damage_Burn, Owner);
		}
		OnTorchTouchedNative.Broadcast(Owner, HitActor, BurnPerSecond * DeltaTime);
	}
}

void UGrowthTorchComponent::Publish(const FGameplayTag& EventTag) const
{
	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	AActor* Owner = GetOwner();
	if (Bus && Owner)
	{
		FEventContext Context = FEventContext::Make(EventTag, Owner, Owner);
		Context.Magnitude = GetFuel01();
		Bus->Broadcast(EventTag, Context);
	}
}

FInstancedStruct UGrowthTorchComponent::CaptureState_Implementation() const
{
	FGrowthTorchSaveData Data;
	Data.Fuel = Fuel;
	return FInstancedStruct::Make(Data);
}

void UGrowthTorchComponent::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FGrowthTorchSaveData* Data = InState.GetPtr<FGrowthTorchSaveData>())
	{
		Fuel = FMath::Clamp(Data->Fuel, 0.f, MaxFuel);
		OnFuelChanged.Broadcast(GetFuel01());
	}
}
