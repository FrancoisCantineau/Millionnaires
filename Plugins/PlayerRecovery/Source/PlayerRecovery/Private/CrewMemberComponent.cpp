#include "CrewMemberComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"

UCrewMemberComponent::UCrewMemberComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UCrewMemberComponent* UCrewMemberComponent::Find(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UCrewMemberComponent>() : nullptr;
}

void UCrewMemberComponent::MarkDown()
{
	if (!bIsDown)
	{
		bIsDown = true;
		OnDown.Broadcast();
	}
}

void UCrewMemberComponent::MarkRecovered()
{
	if (bIsDown)
	{
		bIsDown = false;
		SetCarrier(nullptr);
		OnRecovered.Broadcast();
	}
}

void UCrewMemberComponent::SetCarrier(AActor* NewCarrier)
{
	Carrier = NewCarrier;
	bIsBeingCarried = NewCarrier != nullptr;
}

FVector UCrewMemberComponent::GetBodyLocation() const
{
	if (const AActor* By = Carrier.Get())
	{
		return By->GetActorLocation();
	}
	const AActor* Body = GetOwner();
	if (const ACharacter* Character = Cast<ACharacter>(Body))
	{
		const USkeletalMeshComponent* Mesh = Character->GetMesh();
		if (Mesh && Mesh->IsSimulatingPhysics())
		{
			return Mesh->Bounds.Origin;
		}
	}
	return Body ? Body->GetActorLocation() : FVector::ZeroVector;
}
