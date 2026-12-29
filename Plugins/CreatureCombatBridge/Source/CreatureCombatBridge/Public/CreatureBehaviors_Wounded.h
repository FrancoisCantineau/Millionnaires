#pragma once

#include "CoreMinimal.h"
#include "CreatureBehavior.h"
#include "CreatureBehaviors_Wounded.generated.h"

/** Shaken by a hit: stops dead for a moment, even in the middle of an attack. Added by the bridge. */
UCLASS(meta = (DisplayName = "Stagger"))
class CREATURECOMBATBRIDGE_API UCreatureBehavior_Stagger : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_Stagger();

	void Stagger(float Duration);

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;

private:
	float Until = -1.f;
};

/** Badly hurt: runs out of sight, stays hidden a while, then comes back for good. Added by the bridge. */
UCLASS(meta = (DisplayName = "Flee Wounded"))
class CREATURECOMBATBRIDGE_API UCreatureBehavior_FleeWounded : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_FleeWounded();

	void Flee(float Duration);

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnExit_Implementation() override;

private:
	bool RunToCover(const FCreatureKnowledge& Knowledge);

	float Until = -1.f;
	float NextSearch = 0.f;
};
