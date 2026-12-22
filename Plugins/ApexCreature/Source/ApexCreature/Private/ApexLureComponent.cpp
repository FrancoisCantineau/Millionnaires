#include "ApexLureComponent.h"

#include "ApexCreatureSubsystem.h"

void UApexLureComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(this))
	{
		Apex->RegisterLure(this);
	}
}

void UApexLureComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(this))
	{
		Apex->UnregisterLure(this);
	}
	Super::EndPlay(EndPlayReason);
}

float UApexLureComponent::Drain(float Amount)
{
	const float Taken = FMath::Clamp(Amount, 0.f, Charge);
	if (Taken <= 0.f)
	{
		return 0.f;
	}
	Charge -= Taken;
	if (Charge < KINDA_SMALL_NUMBER)
	{
		Charge = 0.f;
	}
	OnDrained.Broadcast(Charge);
	return Taken * Satiety;
}
