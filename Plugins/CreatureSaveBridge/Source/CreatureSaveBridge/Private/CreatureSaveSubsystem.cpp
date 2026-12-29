#include "CreatureSaveSubsystem.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "CombatCoreTags.h"
#include "CreatureComponent.h"
#include "FunctionLibrary/HealthLibrary.h"
#include "GameFramework/Pawn.h"

UCreatureSaveSubsystem::UCreatureSaveSubsystem()
{
	RecordKey = TEXT("Creatures");
	TrackedClass = APawn::StaticClass();
	bSavePlacedTransform = true;
}

bool UCreatureSaveSubsystem::IsTracked(const AActor& Actor) const
{
	return UCreatureComponent::FindCreatureComponent(&Actor) != nullptr;
}

bool UCreatureSaveSubsystem::IsGone(const AActor& Actor) const
{
	AActor* Creature = const_cast<AActor*>(&Actor);
	const UAbilitySystemComponent* AbilitySystem = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Creature);
	if (AbilitySystem && AbilitySystem->HasMatchingGameplayTag(CombatCoreTags::State_Dead))
	{
		return true;
	}
	float Current = 0.f;
	float Max = 0.f;
	return UHealthLibrary::GetHealth(Creature, Current, Max) && Max > 0.f && Current <= 0.f;
}

FInstancedStruct UCreatureSaveSubsystem::CaptureActor(const AActor& Actor) const
{
	FCreatureSaveData Data;
	float Current = 0.f;
	float Max = 0.f;
	if (UHealthLibrary::GetHealth(const_cast<AActor*>(&Actor), Current, Max) && Max > 0.f)
	{
		Data.Health01 = Current / Max;
	}
	return FInstancedStruct::Make(Data);
}

void UCreatureSaveSubsystem::RestoreActor(AActor& Actor, const FInstancedStruct& State)
{
	const FCreatureSaveData* Data = State.GetPtr<FCreatureSaveData>();
	float Current = 0.f;
	float Max = 0.f;
	if (Data && Data->Health01 > 0.f && UHealthLibrary::GetHealth(&Actor, Current, Max) && Max > 0.f)
	{
		UHealthLibrary::ModifyHealth(&Actor, Data->Health01 * Max - Current);
	}
}
