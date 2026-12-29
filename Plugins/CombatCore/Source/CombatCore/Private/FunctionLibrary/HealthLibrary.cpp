// HealthLibrary.cpp
#include "FunctionLibrary/HealthLibrary.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameplayAbilitySystem/Attributes/BaseAttributeSet.h"

FOnScaleHealthChange UHealthLibrary::OnScaleHealthChange;

namespace HealthLibrary_Private
{
	static UAbilitySystemComponent* FindHealthASC(AActor* Actor)
	{
		if (!Actor)
		{
			return nullptr;
		}

		UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Actor);
		if (!ASC || !ASC->HasAttributeSetForAttribute(UBaseAttributeSet::GetHealthAttribute()))
		{
			return nullptr;
		}
		return ASC;
	}
}

bool UHealthLibrary::GetHealth(AActor* Actor, float& OutCurrent, float& OutMax)
{
	OutCurrent = 0.f;
	OutMax = 0.f;

	UAbilitySystemComponent* ASC = HealthLibrary_Private::FindHealthASC(Actor);
	if (!ASC)
	{
		return false;
	}

	OutCurrent = ASC->GetNumericAttribute(UBaseAttributeSet::GetHealthAttribute());
	OutMax = ASC->GetNumericAttribute(UBaseAttributeSet::GetMaxHealthAttribute());
	return true;
}

float UHealthLibrary::GetHealthPercent(AActor* Actor)
{
	float Current = 0.f;
	float Max = 0.f;
	if (!GetHealth(Actor, Current, Max) || Max <= 0.f)
	{
		return 0.f;
	}
	return (Current / Max) * 100.f;
}

bool UHealthLibrary::ModifyHealth(AActor* Actor, float Delta)
{
	UAbilitySystemComponent* ASC = HealthLibrary_Private::FindHealthASC(Actor);
	if (!ASC)
	{
		return false;
	}

	const float Current = ASC->GetNumericAttribute(UBaseAttributeSet::GetHealthAttribute());
	const float Max = ASC->GetNumericAttribute(UBaseAttributeSet::GetMaxHealthAttribute());
	ASC->SetNumericAttributeBase(UBaseAttributeSet::GetHealthAttribute(), FMath::Clamp(Current + Delta, 0.f, Max));
	return true;
}

bool UHealthLibrary::ChangeHealth(AActor* Actor, float Delta)
{
	float Multiplier = 1.f;
	OnScaleHealthChange.Broadcast(Actor, Delta, Multiplier);
	return ModifyHealth(Actor, Delta * FMath::Max(0.f, Multiplier));
}
