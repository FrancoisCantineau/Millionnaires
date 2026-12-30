#pragma once

#include "CoreMinimal.h"
#include "ShortcutActor.h"
#include "ShortcutDebris.generated.h"

class UBoxComponent;

/**
 * Something that fills a duct or a corridor, cleared piece by piece: rubble, crates, collapsed panels.
 *
 * Dress the obstruction with ordinary mesh actors in the level, then list them in Pieces: each step of the
 * work takes one away, in that order. The pieces cleared stay cleared, even if the player gives up halfway.
 * Clearable from both sides, unless the shortcut's Opens From says otherwise. Size Blocker and Handle to the
 * obstruction. Inside a duct, the crawl volume stays as it is.
 */
UCLASS(Blueprintable)
class SHIPSHORTCUTS_API AShortcutDebris : public AShortcutActor
{
	GENERATED_BODY()

public:
	AShortcutDebris();

	/** The meshes in the way, in the order they go. One step of work each. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Shortcut")
	TArray<TObjectPtr<AActor>> Pieces;

	/** Stops pawns until everything is cleared. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shortcut")
	TObjectPtr<UBoxComponent> Blocker;

	/** Each piece taken away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Opening")
	TObjectPtr<USoundBase> PieceSound;

protected:
	virtual void BeginPlay() override;
	virtual void HandleOpened(bool bFromSave) override;
	virtual void HandleClosed() override;

private:
	UFUNCTION()
	void HandleStep(int32 StepsDone, bool bFromSave);

	/** Hides the first pieces, shows the others. */
	void ShowPieces(int32 Cleared);
};
