#include "HungerComponent.h"
#include "NeedsSystemModule.h"

UHungerComponent::UHungerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Hunger moves slowly: no need to update every frame.
	PrimaryComponentTick.TickInterval = 0.5f;
}

void UHungerComponent::BeginPlay()
{
	Super::BeginPlay();
	Satiety = MaxSatiety * StartingRatio;
	bIsStarving = Satiety <= StarvingThreshold;
	OnSatietyChanged.Broadcast(Satiety, MaxSatiety);
}

void UHungerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bDecayPaused && DecayPerSecond > 0.f && Satiety > 0.f)
	{
		AddSatiety(-DecayPerSecond * DeltaTime);
	}
}

float UHungerComponent::AddSatiety(float Amount)
{
	const float Previous = Satiety;
	SetSatiety(Satiety + Amount);
	return Satiety - Previous;
}

void UHungerComponent::SetSatiety(float NewSatiety)
{
	const float Clamped = FMath::Clamp(NewSatiety, 0.f, MaxSatiety);
	if (FMath::IsNearlyEqual(Clamped, Satiety))
	{
		return;
	}

	Satiety = Clamped;
	OnSatietyChanged.Broadcast(Satiety, MaxSatiety);
	UpdateStarving();
}

void UHungerComponent::UpdateStarving()
{
	const bool bNowStarving = Satiety <= StarvingThreshold;
	if (bNowStarving != bIsStarving)
	{
		bIsStarving = bNowStarving;
		UE_LOG(LogNeeds, Log, TEXT("[Hunger] '%s' starving=%d"), *GetNameSafe(GetOwner()), bIsStarving ? 1 : 0);
		OnStarvingChanged.Broadcast(bIsStarving);
	}
}
