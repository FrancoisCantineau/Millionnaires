#include "PlayerRecoveryInteractionBridge.h"

#include "BodyCarryInteractionComponent.h"
#include "CrewRelaySubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

bool UPlayerRecoveryInteractionBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPlayerRecoveryInteractionBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(&InWorld))
	{
		BodyHandle = Relay->OnBodyAdded.AddUObject(this, &UPlayerRecoveryInteractionBridge::HandleBodyAdded);
	}
}

void UPlayerRecoveryInteractionBridge::Deinitialize()
{
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(GetWorld()))
	{
		Relay->OnBodyAdded.Remove(BodyHandle);
	}
	Super::Deinitialize();
}

void UPlayerRecoveryInteractionBridge::HandleBodyAdded(AActor* Body, bool bRestored)
{
	if (Body && !Body->FindComponentByClass<UBodyCarryInteractionComponent>())
	{
		UBodyCarryInteractionComponent* Carry = NewObject<UBodyCarryInteractionComponent>(Body, TEXT("BodyCarryInteraction"));
		Carry->RegisterComponent();
	}
}
