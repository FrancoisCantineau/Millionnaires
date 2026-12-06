#include "GameplayAbilitySystem/CharacterGASSetup.h"
#include "CombatCoreTags.h"

#include "AbilitySystemComponent.h"
#include "Components/Characters/DeathHandlerComponent.h"
#include "GameplayAbilitySystem/Data/AbilityInfosStruct.h"
#include "GameplayEffect.h"
#include "CombatCoreModule.h"

bool FCharacterGASSetup::InitAttributes(UAbilitySystemComponent* ASC, TSubclassOf<UGameplayEffect> InitEffect, float MaxHealth, UObject* SourceObject)
{
	if (!ASC)
	{
		UE_LOG(LogCombatCore, Error, TEXT("[GAS] InitAttributes on '%s': no ability system component."), *GetNameSafe(SourceObject));
		return false;
	}

	if (!InitEffect)
	{
		UE_LOG(LogCombatCore, Error, TEXT("[GAS] '%s': no InitAttributesEffect."), *GetNameSafe(SourceObject));
		return false;
	}

	FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
	Context.AddSourceObject(SourceObject);

	const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(InitEffect, 1.f, Context);
	if (!Spec.IsValid())
	{
		return false;
	}

	Spec.Data->SetSetByCallerMagnitude(CombatCoreTags::Data_Base_Health_Current, MaxHealth);
	Spec.Data->SetSetByCallerMagnitude(CombatCoreTags::Data_Base_Health_Max, MaxHealth);

	ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	return true;
}

void FCharacterGASSetup::GiveAbilities(UAbilitySystemComponent* ASC, const TArray<FAbilityInfosStruct>& Abilities, UObject* SourceObject, TArray<FAbilityInfosStruct>& OutSorted)
{
	OutSorted.Empty();
	if (!ASC)
	{
		return;
	}

	for (const FAbilityInfosStruct& Entry : Abilities)
	{
		if (!Entry.Ability || !Entry.ShouldActivate)
		{
			continue;
		}

		OutSorted.Add(Entry);
		ASC->GiveAbility(FGameplayAbilitySpec(Entry.Ability, 1, INDEX_NONE, SourceObject));
	}

	OutSorted.Sort([](const FAbilityInfosStruct& A, const FAbilityInfosStruct& B)
	{
		return A.Priority < B.Priority;
	});
}

void FCharacterGASSetup::HandleDeadTag(AActor* Owner, UDeathHandlerComponent*& CachedHandler, int32 NewCount)
{
	if (NewCount <= 0 || !Owner)
	{
		return;
	}

	// The death handler is added in Blueprint, not created in C++: find it on first use.
	if (!CachedHandler)
	{
		CachedHandler = Owner->FindComponentByClass<UDeathHandlerComponent>();
	}

	if (CachedHandler)
	{
		CachedHandler->ExecuteDeath();
	}
	else
	{
		UE_LOG(LogCombatCore, Warning, TEXT("%s has no DeathHandlerComponent: death behaviours skipped."), *Owner->GetName());
	}
}
