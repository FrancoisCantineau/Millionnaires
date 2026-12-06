#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "ActionGateInterface.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UActionGateInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Something on an actor that can forbid an action (jump, interact, use...) for a while, for
 * example ContextFramework's UActionComponent while a context blocks that action.
 *
 * Feature plugins ask "may this actor do X right now?" through CanActorPerform without knowing
 * who answers, so they never depend on the plugin that owns the blocking rules.
 */
class GAMEPLAYCORE_API IActionGateInterface
{
	GENERATED_BODY()

public:
	/** False if this gate currently blocks ActionTag. */
	virtual bool CanPerformAction(const FGameplayTag& ActionTag) const = 0;

	/** True unless the actor itself or one of its components blocks ActionTag.
	 *  An invalid tag or an actor without any gate is always allowed. */
	static bool CanActorPerform(const AActor* Actor, const FGameplayTag& ActionTag);
};
