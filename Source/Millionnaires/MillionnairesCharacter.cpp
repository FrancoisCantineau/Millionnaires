// Copyright Epic Games, Inc. All Rights Reserved.

#include "MillionnairesCharacter.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

// Context framework
#include "ActionComponent.h"
#include "ContextCameraComponent.h"
#include "ContextComponent.h"
#include "ContextTransitionComponent.h"
#include "Characters/Player/CharacterStateComponent.h"
#include "Animation/AnimInstance.h"
#include "Data/CharacterDefinition.h"
#include "Engine/SkeletalMesh.h"

AMillionnairesCharacter::AMillionnairesCharacter(const FObjectInitializer& ObjectInitializer)
	// The player Blueprints add their own motion warping / contextual anim components:
	// skip the base ones so there is only one of each (the motion warping notify uses the first it finds).
	: Super(ObjectInitializer
		.DoNotCreateDefaultSubobject(ABaseCharacter::MotionWarpingComponentName)
		.DoNotCreateDefaultSubobject(ABaseCharacter::ContextualAnimComponentName))
{
	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// The full body is only for others (and shadows); the owner sees the first person arms.
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;

	// Context framework
	ContextComponent = CreateDefaultSubobject<UContextComponent>(TEXT("ContextComponent"));
	ActionComponent = CreateDefaultSubobject<UActionComponent>(TEXT("ActionComponent"));
	CameraComponent = CreateDefaultSubobject<UContextCameraComponent>(TEXT("ContextCameraComponent"));
	ContextTransitionComponent = CreateDefaultSubobject<UContextTransitionComponent>(TEXT("ContextTransitionComponent"));

	CharacterStateComponent = CreateDefaultSubobject<UCharacterStateComponent>(TEXT("CharacterStateComponent"));
}

void AMillionnairesCharacter::ApplyCharacterDefinition(UCharacterDefinition* Definition)
{
	if (!Definition)
	{
		return;
	}

	if (USkeletalMesh* WorldMesh = Definition->GetWorldMesh())
	{
		GetMesh()->SetSkeletalMesh(WorldMesh);
	}
	if (TSubclassOf<UAnimInstance> WorldAnimClass = Definition->GetWorldAnimClass())
	{
		GetMesh()->SetAnimInstanceClass(WorldAnimClass);
	}

	if (FirstPersonMesh)
	{
		if (USkeletalMesh* ArmsMesh = Definition->GetFirstPersonMesh())
		{
			FirstPersonMesh->SetSkeletalMesh(ArmsMesh);
		}
		if (TSubclassOf<UAnimInstance> ArmsAnimClass = Definition->GetFirstPersonAnimClass())
		{
			FirstPersonMesh->SetAnimInstanceClass(ArmsAnimClass);
		}
	}
}

void AMillionnairesCharacter::AddStateTag_Implementation(FGameplayTag StateTag)
{
	StateTags.AddTag(StateTag);
}

void AMillionnairesCharacter::RemoveStateTag_Implementation(FGameplayTag StateTag)
{
	StateTags.RemoveTag(StateTag);
}

bool AMillionnairesCharacter::HasStateTag_Implementation(FGameplayTag StateTag)
{
	return StateTags.HasTag(StateTag);
}
