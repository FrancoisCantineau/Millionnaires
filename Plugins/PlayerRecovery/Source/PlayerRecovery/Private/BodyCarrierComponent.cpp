#include "BodyCarrierComponent.h"

#include "BodyRagdoll.h"
#include "Components/CapsuleComponent.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/SkeletalMeshComponent.h"
#include "CrewMemberComponent.h"
#include "CrewRelaySubsystem.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PlayerRecoveryModule.h"
#include "PlayerRecoverySettings.h"
#include "RecoveryPoint.h"

// Shared with UCrewRelaySubsystem (BodyRagdoll.h).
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

	/** The body stays down: no capsule, no movement, the mesh ragdolls. */
	void LayDown(AActor* Body)
	{
		const ACharacter* Character = Cast<ACharacter>(Body);
		if (!Character)
		{
			return;
		}
		if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->DisableMovement();
		}
		if (USkeletalMeshComponent* Mesh = Character->GetMesh())
		{
			Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			// Ragdoll profiles ignore the traces that look for something to use.
			Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			Mesh->SetSimulatePhysics(true);
		}
	}
}

UBodyCarrierComponent::UBodyCarrierComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // ticks only while carrying
}

UBodyCarrierComponent* UBodyCarrierComponent::FindOrAdd(AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}
	UBodyCarrierComponent* Carrier = Actor->FindComponentByClass<UBodyCarrierComponent>();
	if (!Carrier)
	{
		Carrier = NewObject<UBodyCarrierComponent>(Actor, TEXT("BodyCarrierAuto"));
		Carrier->RegisterComponent();
	}
	return Carrier;
}

void UBodyCarrierComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The level going away is not a drop: the save keeps the body with its carrier.
	if (IsCarrying() && EndPlayReason == EEndPlayReason::Destroyed)
	{
		ReleaseBody();
	}
	Super::EndPlay(EndPlayReason);
}

bool UBodyCarrierComponent::CanReach(const AActor* Body) const
{
	const AActor* Owner = GetOwner();
	const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body);
	return Owner && Crew && Body != Owner && Crew->IsDown() && !Crew->IsBeingCarried()
		&& FVector::DistSquared(Crew->GetBodyLocation(), Owner->GetActorLocation()) <= FMath::Square(MaxPickUpDistance);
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
	double BestDistance = TNumericLimits<double>::Max();
	for (AActor* Body : Relay->GetDownedBodies())
	{
		if (!CanReach(Body))
		{
			continue;
		}
		const double Distance = FVector::DistSquared(UCrewMemberComponent::Find(Body)->GetBodyLocation(), Owner->GetActorLocation());
		if (Distance < BestDistance)
		{
			Best = Body;
			BestDistance = Distance;
		}
	}
	return Best;
}

bool UBodyCarrierComponent::PickUpBody(AActor* Body)
{
	if (IsCarrying() || !CanReach(Body))
	{
		return false;
	}
	UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body);
	Crew->SetCarrier(GetOwner());

	BodyCarry::FreezeRagdoll(Body);
	Body->SetActorHiddenInGame(true);
	Body->SetActorEnableCollision(false);
	CarriedBody = Body;
	StartSlowdown();

	UE_LOG(LogPlayerRecovery, Log, TEXT("%s carries %s."), *GetNameSafe(GetOwner()), *Crew->CrewId.ToString());
	OnPickedUp.Broadcast(Body);
	return true;
}

FVector UBodyCarrierComponent::GetDropLocation() const
{
	const AActor* Owner = GetOwner();
	const FVector From = Owner->GetActorLocation();
	const FVector To = From + Owner->GetActorForwardVector() * 80.f;
	// Not into the wall the carrier faces.
	const UWorld* World = GetWorld();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BodyDrop), false, Owner);
	Params.AddIgnoredActor(CarriedBody.Get());
	FHitResult Hit;
	if (World && World->SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(30.f), Params))
	{
		return Hit.bStartPenetrating ? From : Hit.Location;
	}
	return To;
}

bool UBodyCarrierComponent::IsNearRecoveryPoint() const
{
	return GetOwner() && ARecoveryPoint::FindBodyDropPoint(this, GetOwner()->GetActorLocation(), GetDefault<UPlayerRecoverySettings>()->RecoveryRadius) != nullptr;
}

AActor* UBodyCarrierComponent::PutDown()
{
	AActor* Body = CarriedBody.Get();
	AActor* Owner = GetOwner();
	StopSlowdown();
	if (!Body || !Owner)
	{
		CarriedBody.Reset();
		return nullptr;
	}

	const FVector DropLocation = GetDropLocation();
	CarriedBody.Reset();
	Body->TeleportTo(DropLocation, FRotator(0.f, Owner->GetActorRotation().Yaw, 0.f), false, true);
	Body->SetActorHiddenInGame(false);
	Body->SetActorEnableCollision(true);
	if (UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body))
	{
		Crew->SetCarrier(nullptr);
	}
	BodyCarry::LayDown(Body);
	OnDropped.Broadcast(Body);
	return Body;
}

void UBodyCarrierComponent::ReleaseBody()
{
	PutDown();
}

bool UBodyCarrierComponent::DropBody()
{
	// Same place as IsNearRecoveryPoint, so that the prompt never lies.
	ARecoveryPoint* Point = GetOwner() ? ARecoveryPoint::FindBodyDropPoint(this, GetOwner()->GetActorLocation(), GetDefault<UPlayerRecoverySettings>()->RecoveryRadius) : nullptr;
	AActor* Body = PutDown();
	UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(this);
	return Body && Point && Relay && Relay->RecoverBody(Body, Point);
}

void UBodyCarrierComponent::StartSlowdown()
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement || BaseWalkSpeed >= 0.f)
	{
		return;
	}
	BaseWalkSpeed = Movement->MaxWalkSpeed;
	SlowedWalkSpeed = BaseWalkSpeed * CarrySpeedMultiplier;
	Movement->MaxWalkSpeed = SlowedWalkSpeed;
	SetComponentTickEnabled(true);
}

void UBodyCarrierComponent::StopSlowdown()
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (Movement && BaseWalkSpeed >= 0.f)
	{
		// Someone else set the speed since the last tick: that is the speed to keep.
		if (FMath::IsNearlyEqual(Movement->MaxWalkSpeed, SlowedWalkSpeed))
		{
			Movement->MaxWalkSpeed = BaseWalkSpeed;
		}
	}
	BaseWalkSpeed = -1.f;
	SetComponentTickEnabled(false);
}

void UBodyCarrierComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement || BaseWalkSpeed < 0.f)
	{
		return;
	}
	// Sprint, hunger, a weapon... changed the speed: slow the new one down.
	if (!FMath::IsNearlyEqual(Movement->MaxWalkSpeed, SlowedWalkSpeed))
	{
		BaseWalkSpeed = Movement->MaxWalkSpeed;
		SlowedWalkSpeed = BaseWalkSpeed * CarrySpeedMultiplier;
		Movement->MaxWalkSpeed = SlowedWalkSpeed;
	}
}
