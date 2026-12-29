#pragma once

#include "CoreMinimal.h"
#include "ShortcutActor.h"
#include "ShortcutDoor.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/**
 * A door barred on one side: lift the bar from the front (red arrow), and it stays open for good.
 * Place the leaf and the bar SHUT; the offsets and rotations are where they go. Without a leaf, it can
 * simply be the bar of an ordinary ship door: put that door in the shortcut's Linked Actors.
 */
UCLASS(Blueprintable)
class SHIPSHORTCUTS_API AShortcutDoor : public AShortcutActor
{
	GENERATED_BODY()

public:
	AShortcutDoor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shortcut")
	TObjectPtr<UStaticMeshComponent> Frame;

	/** Turns around its own pivot: put the pivot on the hinges, or slide it with Leaf Offset. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shortcut")
	TObjectPtr<UStaticMeshComponent> Leaf;

	/** The bar or the bolt, moved first. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shortcut")
	TObjectPtr<UStaticMeshComponent> Bar;

	/** Stops pawns while shut. Size it to the doorway. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shortcut")
	TObjectPtr<UBoxComponent> Blocker;

	/** Turned off when a linked door does the blocking. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Opening")
	bool bUseBlocker = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Opening")
	FRotator LeafRotation = FRotator(0.f, -100.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Opening")
	FVector LeafOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Opening")
	FVector BarOffset = FVector(0.f, 60.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Opening")
	FRotator BarRotation = FRotator::ZeroRotator;

protected:
	virtual void BeginPlay() override;
	virtual void ApplyOpenAlpha(float Alpha) override;

private:
	FTransform LeafShut;
	FTransform BarShut;
};
