#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TraversalMovesPassagesBridge.generated.h"

class AActor;

/**
 * PROJECT GLUE between TraversalMoves and Passages.
 *  - While a character crawls in a duct (Passage Crawl component), mantle, vault, ledge hang, ladder
 *    and slide are refused, and a running one stops (a slide that enters a duct ends there).
 *  - Prone can be neither started nor left inside a duct: Traversal.Move.Prone is added to every
 *    crawl component's BlockedActions. Lying down at a duct mouth and crawling in works (the duct
 *    keeps its own height, prone comes back on the way out).
 *  - Nothing needed for raised vents: a mantle that only fits crouched climbs into the opening.
 * Disable this plugin and the two features ignore each other.
 */
UCLASS()
class TRAVERSALMOVESPASSAGESBRIDGE_API UTraversalMovesPassagesBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleActorSpawned(AActor* Actor);
	static void BlockProneInDucts(AActor* Actor);

	FDelegateHandle SpawnHandle;
};
