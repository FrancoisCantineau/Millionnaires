#include "CreatureBehavior.h"
#include "CreatureBrainComponent.h"

#include "AIController.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

APawn* UCreatureBehavior::GetPawn() const
{
	const UCreatureBrainComponent* B = OwningBrain.Get();
	return B ? B->GetPawn() : nullptr;
}

AAIController* UCreatureBehavior::GetController() const
{
	const UCreatureBrainComponent* B = OwningBrain.Get();
	return B ? B->GetAIController() : nullptr;
}

const FCreatureKnowledge& UCreatureBehavior::GetKnowledge() const
{
	static const FCreatureKnowledge Empty;
	const UCreatureBrainComponent* B = OwningBrain.Get();
	return B ? B->GetKnowledge() : Empty;
}

bool UCreatureBehavior::IsOnCooldown() const
{
	return CooldownUntil > 0.0f && Now() < CooldownUntil;
}

void UCreatureBehavior::Finish(float CooldownOverride)
{
	bFinishRequested = true;
	bLocked = false;
	const float Cooldown = CooldownOverride >= 0.0f ? CooldownOverride : CooldownAfterFinish;
	CooldownUntil = Cooldown > 0.0f ? Now() + Cooldown : -1.0f;
}

FString UCreatureBehavior::GetDebugName() const
{
	FString Name = GetClass()->GetName();
	Name.RemoveFromStart(TEXT("CreatureBehavior_"));
	Name.RemoveFromEnd(TEXT("_C"));
	return Name;
}

UWorld* UCreatureBehavior::GetWorld() const
{
	if (HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject))
	{
		return nullptr;
	}
	const UCreatureBrainComponent* B = OwningBrain.Get();
	return B ? B->GetWorld() : nullptr;
}

bool UCreatureBehavior::CanBeInterruptedBy(const UCreatureBehavior* Other, float OtherScore) const
{
	if (bLocked)
	{
		return OtherScore >= LockedInterruptScore;
	}
	return true;
}

float UCreatureBehavior::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0f;
}
