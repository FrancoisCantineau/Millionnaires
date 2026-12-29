#include "DeathBehaviorRecover.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "CombatCoreTags.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "FunctionLibrary/HealthLibrary.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CrewRelaySubsystem.h"
#include "GameFramework/Pawn.h"
#include "RecoveryComponent.h"

void UDeathBehaviorRecover::Execute()
{
	APawn* Pawn = Cast<APawn>(Owner);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return; // a body hit again: nobody is behind these eyes anymore
	}
	if (bTryCrewRelay)
	{
		UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(Owner);
		if (Relay && Relay->HandlePlayerDown(Pawn))
		{
			return; // this body stays down; the player continues with another crew member
		}
	}

	URecoveryComponent* Recovery = URecoveryComponent::FindOrAdd(Owner);
	Recovery->OnWakingUp.AddUniqueDynamic(this, &UDeathBehaviorRecover::HandleWakingUp);
	Recovery->StartRecovery();
}

void UDeathBehaviorRecover::HandleWakingUp(ARecoveryPoint* Point)
{
	if (URecoveryComponent* Recovery = Owner ? Owner->FindComponentByClass<URecoveryComponent>() : nullptr)
	{
		Recovery->OnWakingUp.RemoveDynamic(this, &UDeathBehaviorRecover::HandleWakingUp);
	}
	Revive();
}

void UDeathBehaviorRecover::Revive()
{
	if (!Owner)
	{
		return;
	}

	// 1) Not dead anymore for GAS.
	if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner))
	{
		FGameplayTagContainer DeathAbility(CombatCoreTags::GameplayAbility_Death);
		ASC->CancelAbilities(&DeathAbility);
		// The effect of the death ability too, or a second death would find it still there.
		ASC->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(CombatCoreTags::State_Dead));
		ASC->SetLooseGameplayTagCount(CombatCoreTags::State_Dead, 0);
	}

	// 2) Undo DeathRagdoll, using the class defaults as the reference pose.
	if (ACharacter* Character = Cast<ACharacter>(Owner))
	{
		const ACharacter* Defaults = Character->GetClass()->GetDefaultObject<ACharacter>();
		UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
		USkeletalMeshComponent* Mesh = Character->GetMesh();
		if (Mesh && Capsule)
		{
			Mesh->SetSimulatePhysics(false);
			Mesh->AttachToComponent(Capsule, FAttachmentTransformRules::KeepRelativeTransform);
			if (const USkeletalMeshComponent* DefaultMesh = Defaults ? Defaults->GetMesh() : nullptr)
			{
				Mesh->SetRelativeLocationAndRotation(DefaultMesh->GetRelativeLocation(), DefaultMesh->GetRelativeRotation());
				Mesh->SetCollisionProfileName(DefaultMesh->GetCollisionProfileName());
				Mesh->SetCollisionEnabled(DefaultMesh->GetCollisionEnabled());
			}
		}
		if (Capsule)
		{
			const UCapsuleComponent* DefaultCapsule = Defaults ? Defaults->GetCapsuleComponent() : nullptr;
			Capsule->SetCollisionEnabled(DefaultCapsule ? DefaultCapsule->GetCollisionEnabled() : ECollisionEnabled::QueryAndPhysics);
		}
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->SetMovementMode(MOVE_Walking);
		}
	}

	// 3) Some health back.
	float Current = 0.f;
	float Max = 0.f;
	if (UHealthLibrary::GetHealth(Owner, Current, Max) && Max > 0.f)
	{
		const float Target = Max * RecoveredHealthPercent / 100.f;
		if (Target > Current)
		{
			UHealthLibrary::ModifyHealth(Owner, Target - Current);
		}
	}
}
