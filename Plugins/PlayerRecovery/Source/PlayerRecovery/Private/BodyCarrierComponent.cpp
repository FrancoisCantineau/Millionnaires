#include "BodyCarrierComponent.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "CrewMemberComponent.h"
#include "CrewRelaySubsystem.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PlayerRecoveryModule.h"
#include "PlayerRecoverySettings.h"
#include "RecoveryPoint.h"

namespace BodyCarry
{
	/** A ragdoll mesh simulates on its own: stop it and bring it back on the body's root. */
	void FreezeRagdoll(AActor* Body)
	{
		ACharacter* Character = Cast<ACharacter>(Body);
		USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
		if (!Mesh || !Character->GetCapsuleComponent())
		{
			return;
		}
		Mesh->SetSimulatePhysics(false);
		Mesh->AttachToComponent(Character->GetCapsuleComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		if (const ACharacter* Defaults = Character->GetClass()->GetDefaultObject<ACharacter>())
		{
			if (const USkeletalMeshComponent* DefaultMesh = Defaults->GetMesh())
			{
				Mesh->SetRelativeLocationAndRotation(DefaultMesh->GetRelativeLocation(), DefaultMesh->GetRelativeRotation());
			}
		}
	}

	void RestoreRagdoll(AActor* Body)
	{
		ACharacter* Character = Cast<ACharacter>(Body);
		if (USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr)
		{
			Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Mesh->SetSimulatePhysics(true);
		}
	}
}

UBodyCarrierComponent::UBodyCarrierComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBodyCarrierComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsCarrying())
	{
		DropBody();
	}
	Super::EndPlay(EndPlayReason);
}

AActor* UBodyCarrierComponent::FindBodyInReach() const
{
	const UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(this);
	const AActor* Owner = GetOwner();
	if (!Relay || !Owner)
	{
		return nullptr;
	}
	AActor* Best = nullptr;
	double BestDistance = FMath::Square(static_cast<double>(MaxPickUpDistance));
	for (AActor* Body : Relay->GetDownedBodies())
	{
		const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body);
		if (!Crew || !Crew->IsDown() || Crew->IsBeingCarried())
		{
			continue;
		}
		// A ragdoll's mesh drifts from its root: measure to the mesh when there is one.
		FVector BodyLocation = Body->GetActorLocation();
		if (const ACharacter* Character = Cast<ACharacter>(Body))
		{
			if (Character->GetMesh())
			{
				BodyLocation = Character->GetMesh()->GetComponentLocation();
			}
		}
		const double Distance = FVector::DistSquared(BodyLocation, Owner->GetActorLocation());
		if (Distance <= BestDistance)
		{
			Best = Body;
			BestDistance = Distance;
		}
	}
	return Best;
}

bool UBodyCarrierComponent::PickUpBody(AActor* Body)
{
	if (IsCarrying() || !Body || Body == GetOwner())
	{
		return false;
	}
	if (Body != FindBodyInReach())
	{
		return false;
	}
	UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body);
	Crew->SetBeingCarried(true);

	BodyCarry::FreezeRagdoll(Body);
	Body->SetActorHiddenInGame(true);
	Body->SetActorEnableCollision(false);
	CarriedBody = Body;
	ApplySpeed(true);

	UE_LOG(LogPlayerRecovery, Log, TEXT("%s carries %s."), *GetNameSafe(GetOwner()), *Crew->CrewId.ToString());
	OnPickedUp.Broadcast(Body);
	return true;
}

bool UBodyCarrierComponent::DropBody()
{
	AActor* Body = CarriedBody.Get();
	AActor* Owner = GetOwner();
	CarriedBody.Reset();
	ApplySpeed(false);
	if (!Body || !Owner)
	{
		return false;
	}

	const FVector DropLocation = Owner->GetActorLocation() + Owner->GetActorForwardVector() * 80.f;
	Body->TeleportTo(DropLocation, FRotator(0.f, Owner->GetActorRotation().Yaw, 0.f), false, true);
	Body->SetActorHiddenInGame(false);
	Body->SetActorEnableCollision(true);
	if (ACharacter* Character = Cast<ACharacter>(Body))
	{
		// The body stays down: no capsule, the mesh ragdolls.
		if (Character->GetCapsuleComponent())
		{
			Character->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
	BodyCarry::RestoreRagdoll(Body);

	if (UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body))
	{
		Crew->SetBeingCarried(false);
	}
	OnDropped.Broadcast(Body);

	const float Radius = GetDefault<UPlayerRecoverySettings>()->RecoveryRadius;
	if (ARecoveryPoint* Point = ARecoveryPoint::FindBodyDropPoint(this, DropLocation, Radius))
	{
		if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(this))
		{
			return Relay->RecoverBody(Body, Point);
		}
	}
	return false;
}

void UBodyCarrierComponent::ApplySpeed(bool bCarrying)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement)
	{
		return;
	}
	if (bCarrying && SavedMaxWalkSpeed < 0.f)
	{
		SavedMaxWalkSpeed = Movement->MaxWalkSpeed;
		Movement->MaxWalkSpeed *= CarrySpeedMultiplier;
	}
	else if (!bCarrying && SavedMaxWalkSpeed >= 0.f)
	{
		Movement->MaxWalkSpeed = SavedMaxWalkSpeed;
		SavedMaxWalkSpeed = -1.f;
	}
}
