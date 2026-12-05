#include "GameplayAbilitySystem/CharacterGASSetup.h"

#include "AbilitySystemComponent.h"
#include "Components/Characters/DeathHandlerComponent.h"
#include "Data/CharacterDefinition.h"
#include "Millionnaires.h"

bool FCharacterGASSetup::InitAttributes(UAbilitySystemComponent* ASC, const UCharacterDefinition* Definition, UObject* SourceObject)
{
	if (!ASC || !Definition)
	{
		UE_LOG(LogMillionnaires, Error, TEXT("[GAS] InitAttributes on '%s': ASC or character definition missing."), *GetNameSafe(SourceObject));
		return false;
	}

	if (!Definition->InitAttributesEffect)
	{
		UE_LOG(LogMillionnaires, Error, TEXT("[GAS] '%s': definition '%s' has no InitAttributesEffect."), *GetNameSafe(SourceObject), *GetNameSafe(Definition));
		return false;
	}

	FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
	Context.AddSourceObject(SourceObject);

	const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(Definition->InitAttributesEffect, 1.f, Context);
	if (!Spec.IsValid())
	{
		return false;
	}

	Spec.Data->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag("Data.Base.Health.Current"), Definition->GetMaxHealth());
	Spec.Data->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag("Data.Base.Health.Max"), Definition->GetMaxHealth());

	ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	return true;
}

void FCharacterGASSetup::GiveAbilities(UAbilitySystemComponent* ASC, const UCharacterDefinition* Definition, UObject* SourceObject, TArray<FAbilityInfosStruct>& OutSorted)
{
	OutSorted.Empty();
	if (!ASC || !Definition)
	{
		return;
	}

	for (const FAbilityInfosStruct& Entry : Definition->Abilities)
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
		UE_LOG(LogMillionnaires, Warning, TEXT("%s has no DeathHandlerComponent: death behaviours skipped."), *Owner->GetName());
	}
}
