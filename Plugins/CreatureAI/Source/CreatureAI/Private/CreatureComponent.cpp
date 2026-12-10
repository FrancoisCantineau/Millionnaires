#include "CreatureComponent.h"
#include "CreatureAIModule.h"
#include "CreatureAISettings.h"
#include "CreatureBrainComponent.h"

#include "AIController.h"
#include "GameFramework/Pawn.h"
#include "GameplayTagContainer.h"

UCreatureComponent::UCreatureComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCreatureComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	const FName ThreatTag = UCreatureAISettings::Get()->ThreatActorTag;
	if (!ThreatTag.IsNone())
	{
		Owner->Tags.AddUnique(ThreatTag);
	}

	if (!Archetype)
	{
		UE_LOG(LogCreatureAI, Warning, TEXT("%s: creature component without archetype, the creature will not think."), *Owner->GetName());
	}
}

UCreatureBrainComponent* UCreatureComponent::GetBrain() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const AController* Controller = Pawn ? Pawn->GetController() : nullptr;
	return Controller ? Controller->FindComponentByClass<UCreatureBrainComponent>() : nullptr;
}

bool UCreatureComponent::HasCreatureState(FGameplayTag StateTag) const
{
	const UCreatureBrainComponent* Brain = GetBrain();
	return Brain && Brain->HasStateTag(StateTag);
}

UCreatureComponent* UCreatureComponent::FindCreatureComponent(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UCreatureComponent>() : nullptr;
}
