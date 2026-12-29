// Fill out your copyright notice in the Description page of Project Settings.

/*
 * Millionaire Project, 2026
 * Created by:  "Francki"
 * Last Updated by: "Francki"
 * Class: "BaseAttributeSet" - Source
 * Notes: Hold attributes, the basic ones, for the GAS system mainly
 */


#include "GameplayAbilitySystem/Attributes/BaseAttributeSet.h"
#include "CombatCoreTags.h"
#include "GameplayEffectExtension.h"


#pragma region BaseAttributeSet

void UBaseAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	
	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
}

void UBaseAttributeSet::PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	// Hit reaction only when an effect removes health (not when it heals).
	if (Data.EvaluatedData.Attribute == GetHealthAttribute() && Data.EvaluatedData.Magnitude < 0.f)
	{
		UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
		if (!ASC) return;

		FGameplayTagContainer HitReactionTagContainer;
		HitReactionTagContainer.AddTag(CombatCoreTags::GameplayAbility_HitReaction);
		ASC->TryActivateAbilitiesByTag(HitReactionTagContainer);
	}
}

void UBaseAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	if (Attribute != GetHealthAttribute())
	{
		return;
	}

	UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	// Low health state, updated on every health change (damage, heal or direct set).
	// Set the count instead of adding: loose tags are counted, and adding on every hit stacked them.
	const float Max = GetMaxHealth();
	const bool bLowHealth = Max > 0.f && (NewValue / Max) <= 0.30f;
	ASC->SetLooseGameplayTagCount(CombatCoreTags::State_Health_Low, bLowHealth ? 1 : 0);

	if (NewValue <= 0.f)
	{
		FGameplayTagContainer DeathAbilityTagContainer;
		DeathAbilityTagContainer.AddTag(CombatCoreTags::GameplayAbility_Death);
		const bool bActivated = ASC->TryActivateAbilitiesByTag(DeathAbilityTagContainer);
		// A character without a death ability still dies: its death handler listens to this tag.
		if (!bActivated && Max > 0.f && OldValue > 0.f && !ASC->HasMatchingGameplayTag(CombatCoreTags::State_Dead))
		{
			ASC->SetLooseGameplayTagCount(CombatCoreTags::State_Dead, 1);
		}
	}
}
#pragma endregion BaseAttributeSet

