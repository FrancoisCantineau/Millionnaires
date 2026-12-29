#pragma once

#include "CoreMinimal.h"
#include "ShortcutActor.h"
#include "ShortcutLadder.generated.h"

class UStaticMeshComponent;

/**
 * A folding ladder held up on the upper floor: release it from above and it drops with a crash the
 * creatures hear, then stays down for good.
 *
 * Put the actor on the edge of the UPPER floor, the Ladder mesh raised. DropOffset is how far it goes down.
 * Handle is the catch, on the upper floor; LowerHandle hangs under it, for whoever looks up from below.
 * To climb it: a Traversal Ladder Volume over the ladder once down, listed in the shortcut's Linked Actors.
 */
UCLASS(Blueprintable)
class SHIPSHORTCUTS_API AShortcutLadder : public AShortcutActor
{
	GENERATED_BODY()

public:
	AShortcutLadder();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shortcut")
	TObjectPtr<UStaticMeshComponent> Ladder;

	/** Tells whoever is below that it comes down from above. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shortcut")
	TObjectPtr<UShortcutHandleComponent> LowerHandle;

	/** From raised to down, relative. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Opening")
	FVector DropOffset = FVector(0.f, 0.f, -300.f);

protected:
	virtual void BeginPlay() override;
	virtual void ApplyOpenAlpha(float Alpha) override;

private:
	FVector RaisedLocation = FVector::ZeroVector;
};
