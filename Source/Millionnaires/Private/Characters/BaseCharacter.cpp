/*
 * Millionaire Project, 2025
 * Created by:  "0nnen"
 * Class: "BaseCharacter" - Source
 */

#include "Characters/BaseCharacter.h"
#include "GameplayAbilitySystem/CharacterGASSetup.h"
#include "CombatCoreTags.h"
#include "Components/Characters/DeathHandlerComponent.h"
#include "MotionWarpingComponent.h"
#include "ContextualAnimSceneActorComponent.h"

const FName ABaseCharacter::MotionWarpingComponentName(TEXT("MotionWarpingComponent"));
const FName ABaseCharacter::ContextualAnimComponentName(TEXT("ContextualAnimSceneActorComponent"));

ABaseCharacter::ABaseCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(AscReplicationMode);

	// Optional: child classes that add their own in Blueprint skip them (see AMillionnairesCharacter).
	MotionWarpingComponent = CreateOptionalDefaultSubobject<UMotionWarpingComponent>(ABaseCharacter::MotionWarpingComponentName);
	ContextualAnimSceneActorComponent = CreateOptionalDefaultSubobject<UContextualAnimSceneActorComponent>(ABaseCharacter::ContextualAnimComponentName);
}

void ABaseCharacter::BeginPlay()
{
	Super::BeginPlay();

	InitializeGAS();

	if (AbilitySystemComponent && !DeadTagHandle.IsValid())
	{
		DeadTagHandle = AbilitySystemComponent->RegisterGameplayTagEvent(CombatCoreTags::State_Dead).AddUObject(this, &ABaseCharacter::OnDeadTagChanged);
	}
}

void ABaseCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InitializeGAS();
}

void ABaseCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}
}

void ABaseCharacter::InitializeGAS()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	AbilitySystemComponent->InitAbilityActorInfo(this, this);

	// BeginPlay and PossessedBy can both get here: granting twice duplicated every ability and the init effect.
	if (!bAttributesInitialized)
	{
		InitAttributes();
		GiveAbilities();
		bAttributesInitialized = true;
	}

	BaseAttributesSet = AbilitySystemComponent->GetSet<UBaseAttributeSet>();
	StatusAttributesSet = AbilitySystemComponent->GetSet<UStatusAttributeSet>();
}

UAbilitySystemComponent* ABaseCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ABaseCharacter::InitAttributes()
{
	if (!DataCharacter)
	{
		return;
	}

	InitialStatsEffect = DataCharacter->InitAttributesEffect;
	FCharacterGASSetup::InitAttributes(AbilitySystemComponent, DataCharacter->InitAttributesEffect, DataCharacter->GetMaxHealth(), this);
}

void ABaseCharacter::GiveAbilities()
{
	if (DataCharacter)
	{
		FCharacterGASSetup::GiveAbilities(AbilitySystemComponent, DataCharacter->Abilities, this, AbilitiesSorted);
	}
}

void ABaseCharacter::OnDeadTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	UDeathHandlerComponent* Handler = DeathHandler;
	FCharacterGASSetup::HandleDeadTag(this, Handler, NewCount);
	DeathHandler = Handler;
}
