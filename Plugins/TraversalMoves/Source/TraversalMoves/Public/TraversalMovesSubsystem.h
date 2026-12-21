#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "TraversalMovesSubsystem.generated.h"

class ATraversalRuleVolume;
class UTraversalMovesComponent;

/**
 * Says whether a move may happen: returns false to forbid Move (a Traversal.Move.* tag) for
 * Component right now. Asked before a move starts and every frame while it lasts (a refusal
 * then cancels it: gravity lost while on a ladder, for example).
 */
using FTraversalMoveFilter = TFunction<bool(const UTraversalMovesComponent& Component, const FGameplayTag& Move)>;

/**
 * World registry of Traversal Moves: the characters using it, the rule volumes, and move filters
 * added by other plugins (bridges) without this plugin knowing them.
 */
UCLASS()
class TRAVERSALMOVES_API UTraversalMovesSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Null outside a game world. */
	static UTraversalMovesSubsystem* Get(const UObject* WorldContextObject);

	// ---- Filters ----

	/** Adds a filter owned by Owner (removed with RemoveMoveFilters, or when Owner is destroyed). */
	void AddMoveFilter(const UObject* Owner, FTraversalMoveFilter Filter);

	void RemoveMoveFilters(const UObject* Owner);

	/** Filters and rule volumes at Location agree to Move for Component. */
	bool IsMoveAllowed(const UTraversalMovesComponent& Component, const FGameplayTag& Move, const FVector& Location) const;

	// ---- Registry ----

	void RegisterRuleVolume(ATraversalRuleVolume* Volume);
	void UnregisterRuleVolume(ATraversalRuleVolume* Volume);

	void RegisterMover(UTraversalMovesComponent* Component);
	void UnregisterMover(UTraversalMovesComponent* Component);

	/** Every character using Traversal Moves in this world. */
	UFUNCTION(BlueprintPure, Category = "Traversal Moves")
	TArray<UTraversalMovesComponent*> GetMovers() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FFilterEntry
	{
		TWeakObjectPtr<const UObject> Owner;
		FTraversalMoveFilter Filter;
	};
	TArray<FFilterEntry> Filters;

	TArray<TWeakObjectPtr<ATraversalRuleVolume>> RuleVolumes;
	TArray<TWeakObjectPtr<UTraversalMovesComponent>> Movers;
};
