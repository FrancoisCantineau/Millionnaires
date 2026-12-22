#include "AI/BTTask_AbilityChoice.h"

#include "AIController.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameplayAbilitySystem/AbilityListOwner.h"
#include "BehaviorTree/BehaviorTreeComponent.h"

UBTTask_AbilityChoice::UBTTask_AbilityChoice()
{
	NodeName = TEXT("Choose Ability");
	SelectedAbilityIndexKey.AddIntFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_AbilityChoice, SelectedAbilityIndexKey));
}

EBTNodeResult::Type UBTTask_AbilityChoice::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	const AAIController* AIController = OwnerComp.GetAIOwner();
	APawn* ControlledPawn = AIController ? AIController->GetPawn() : nullptr;
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();

	const IAbilityListOwner* AbilityOwner = Cast<IAbilityListOwner>(ControlledPawn);
	UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(ControlledPawn);
	if (!AbilityOwner || !ASC || !BB)
	{
		return EBTNodeResult::Failed;
	}

	const TArray<FAbilityInfosStruct>& Abilities = AbilityOwner->GetSortedAbilities();
	for (int32 i = 0; i < Abilities.Num(); ++i)
	{
		const FAbilityInfosStruct& Ability = Abilities[i];
		if (!Ability.CanBeCasted || !Ability.Ability)
		{
			continue;
		}

		const FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromClass(Ability.Ability);
		if (!Spec || !Spec->Ability)
		{
			continue;
		}

		if (Spec->Ability->CanActivateAbility(Spec->Handle, ASC->AbilityActorInfo.Get()))
		{
			BB->SetValueAsInt(SelectedAbilityIndexKey.SelectedKeyName, i);
			return EBTNodeResult::Succeeded;
		}
	}

	return EBTNodeResult::Failed;
}
