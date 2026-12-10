#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "LockableInterface.generated.h"

class AActor;

UINTERFACE(MinimalAPI, Blueprintable)
class ULockableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Something that can be locked: a door, a locker, a safe, a kiosk hatch...
 * Whatever holds the key logic (a lock component, a keypad, a quest script) calls ApplyLockState
 * on it; the lockable itself only knows whether it is locked.
 *
 * Interaction rule (InteractionSystem): while a lockable actor is locked, the player interacts
 * with the first component of that actor implementing IInteractionInterface (its lock), not with
 * the actor itself.
 */
class INTERACTIONCONTRACTS_API ILockableInterface
{
	GENERATED_BODY()

public:
	/** Locks or unlocks. LockInstigator = who did it (may be null). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Lock")
	void ApplyLockState(bool bLocked, AActor* LockInstigator);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Lock")
	bool IsLockEngaged() const;

	/** Helpers that work on any object (false / no-op if it does not implement the interface). */
	static bool IsObjectLocked(const UObject* Object);
	static void SetObjectLocked(UObject* Object, bool bLocked, AActor* LockInstigator);
};
