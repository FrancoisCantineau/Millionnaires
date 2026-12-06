// Copyright Epic Games, Inc. All Rights Reserved.

#include "MillionnairesCharacter.h"
#include "GameplayAbilitySystem/CharacterGASSetup.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/Characters/CharacterStatsComponent.h"

//Context Framework"
#include"ActionComponent.h"
#include"ContextComponent.h"
#include"ContextCameraComponent.h"
#include "ContextTransitionComponent.h"
#include "Characters/Player/CharacterStateComponent.h"

#pragma region Command


AMillionnairesCharacter::AMillionnairesCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);

	// configure the character comps
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// Configure character movement
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;



	
	//Add the ability system component
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(AscReplicationMode);

	//Context framework
	ContextComponent = CreateDefaultSubobject<UContextComponent>(TEXT("ContextComponent"));
	ActionComponent = CreateDefaultSubobject<UActionComponent>(TEXT("ActionComponent"));
	CameraComponent =CreateDefaultSubobject<UContextCameraComponent>(TEXT("ContextCameraComponent"));
	ContextTransitionComponent= CreateDefaultSubobject<UContextTransitionComponent>(TEXT("ContextTransitionComponent"));

	CharacterStateComponent = CreateDefaultSubobject<UCharacterStateComponent>(TEXT("CharacterStateComponent"));
}

void AMillionnairesCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(AbilitySystemComponent))
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
		BaseAttributesSet = AbilitySystemComponent->GetSet<UBaseAttributeSet>();
		StatusAttributesSet = AbilitySystemComponent->GetSet<UStatusAttributeSet>();
	}
	if (!bAttributesInitialized)
	{
        
		InitAttributes();
		GiveAbilities();
		bAttributesInitialized = true;
	}
    
	// Tag event registrations
	AbilitySystemComponent->RegisterGameplayTagEvent(FGameplayTag::RequestGameplayTag("State.Dead")).AddUObject(this, &AMillionnairesCharacter::OnDeadTagChanged);

}

UAbilitySystemComponent* AMillionnairesCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AMillionnairesCharacter::InitAttributes()
{
	if (DataCharacter)
	{
		InitialStatsEffect = DataCharacter->InitAttributesEffect;
	}
	if (DataCharacter)
	{
		FCharacterGASSetup::InitAttributes(AbilitySystemComponent, DataCharacter->InitAttributesEffect, DataCharacter->GetMaxHealth(), this);
	}
}

/**
 * Deals with death tag update. Mainly call all the on death streamline
 * @param CallbackTag 
 * @param NewCount death state tag flag
 */
void AMillionnairesCharacter::OnDeadTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	FCharacterGASSetup::HandleDeadTag(this, DeathHandler, NewCount);
}

void AMillionnairesCharacter::GiveAbilities()
{
	if (DataCharacter)
	{
		FCharacterGASSetup::GiveAbilities(AbilitySystemComponent, DataCharacter->Abilities, this, AbilitiesSorted);
	}
}

void AMillionnairesCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
    
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}
}

void AMillionnairesCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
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
