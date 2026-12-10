#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DeckMapPassagesBridge.generated.h"

class APassageBase;
class UPassageSubsystem;

/**
 * PROJECT GLUE between Passages and DeckMap. A passage whose PassageId is the id of a link of the
 * plan (plan editor JSON) drives that link on every map:
 * - hatches and chutes: open = the link is opened (closed or hidden link kinds such as "conduit"
 *   or "secret" appear and the route may take them);
 * - bulkheads and elevators: not passable (sealed, stuck, no power) = the link is blocked.
 * Passages without a PassageId are ignored.
 */
UCLASS()
class DECKMAPPASSAGESBRIDGE_API UDeckMapPassagesBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandlePassageChanged(APassageBase* Passage);

	UFUNCTION()
	void RefreshAll();

	void Apply(const APassageBase* Passage);

	TWeakObjectPtr<UPassageSubsystem> BoundPassages;
};
