/*
 * Millionaire Project, 2025
 * Created by:  "0nnen"
 * Last Updated by: "Francki"
 * Class: "BaseCharacter" - Source
 * Notes: Base character class shared by the player and AI. Contains generic logic and a stats component.
 */

#include "Characters/BaseCharacter.h"
#include "GameplayAbilitySystem/CharacterGASSetup.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/Characters/CharacterStatsComponent.h"
#include "ContextComponent.h"
#include "ActionComponent.h"

ABaseCharacter::ABaseCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{

    //Add the ability system component
    AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
    AbilitySystemComponent->SetIsReplicated(true);
    AbilitySystemComponent->SetReplicationMode(AscReplicationMode);

    // Animation
    MotionWarpingComponent = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarpingComponent"));
    ContextualAnimSceneActorComponent = CreateDefaultSubobject<UContextualAnimSceneActorComponent>(TEXT("ContextualAnimSceneActorComponent"));

 
    
}

void ABaseCharacter::BeginPlay()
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
    AbilitySystemComponent->RegisterGameplayTagEvent(FGameplayTag::RequestGameplayTag("State.Dead")).AddUObject(this, &ABaseCharacter::OnDeadTagChanged);
}


UAbilitySystemComponent* ABaseCharacter::GetAbilitySystemComponent() const
{
    return AbilitySystemComponent;
}

void ABaseCharacter::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);
    
    if (AbilitySystemComponent)
    {
        AbilitySystemComponent->InitAbilityActorInfo(this, this);

        // BeginPlay may already have done it: granting twice duplicated every ability and the init effect.
        if (!bAttributesInitialized)
        {
            GiveAbilities();
            InitAttributes();
            bAttributesInitialized = true;
        }
    }
}

void ABaseCharacter::OnRep_PlayerState()
{
    Super::OnRep_PlayerState();
    
    if (AbilitySystemComponent)
    {
        AbilitySystemComponent->InitAbilityActorInfo(this, this);
    }
}

void ABaseCharacter::InitAttributes()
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
void ABaseCharacter::OnDeadTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	FCharacterGASSetup::HandleDeadTag(this, DeathHandler, NewCount);
}

void ABaseCharacter::GiveAbilities()
{
	if (DataCharacter)
	{
		FCharacterGASSetup::GiveAbilities(AbilitySystemComponent, DataCharacter->Abilities, this, AbilitiesSorted);
	}
}


