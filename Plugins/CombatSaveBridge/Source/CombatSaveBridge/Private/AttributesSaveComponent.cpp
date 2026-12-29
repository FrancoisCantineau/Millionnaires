#include "AttributesSaveComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "CombatSaveSettings.h"
#include "GameplayAbilitySystem/Attributes/BaseAttributeSet.h"
#include "StructUtils/InstancedStruct.h"

namespace AttributesSavePrivate
{
	/** The listed attributes this ability system really has. */
	static TArray<FGameplayAttribute> FindAttributes(UAbilitySystemComponent& AbilitySystem)
	{
		TArray<FGameplayAttribute> All;
		AbilitySystem.GetAllAttributes(All);
		const TArray<FName>& Names = GetDefault<UCombatSaveSettings>()->SavedAttributes;
		All.RemoveAll([&Names](const FGameplayAttribute& Attribute) { return !Names.Contains(FName(*Attribute.GetName())); });
		return All;
	}
}

UAttributesSaveComponent::UAttributesSaveComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FInstancedStruct UAttributesSaveComponent::CaptureState_Implementation() const
{
	FAttributesSaveData Data;
	if (UAbilitySystemComponent* AbilitySystem = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner()))
	{
		for (const FGameplayAttribute& Attribute : AttributesSavePrivate::FindAttributes(*AbilitySystem))
		{
			Data.Values.Add(FName(*Attribute.GetName()), AbilitySystem->GetNumericAttributeBase(Attribute));
		}
	}
	return FInstancedStruct::Make(Data);
}

void UAttributesSaveComponent::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FAttributesSaveData* Data = InState.GetPtr<FAttributesSaveData>();
	UAbilitySystemComponent* AbilitySystem = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
	if (!Data || !AbilitySystem)
	{
		return;
	}
	for (const FGameplayAttribute& Attribute : AttributesSavePrivate::FindAttributes(*AbilitySystem))
	{
		const float* Value = Data->Values.Find(FName(*Attribute.GetName()));
		if (Value && (*Value > 0.f || Attribute != UBaseAttributeSet::GetHealthAttribute()))
		{
			AbilitySystem->SetNumericAttributeBase(Attribute, *Value);
		}
	}
}
