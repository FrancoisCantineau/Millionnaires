#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TraversalMovesZeroGravityBridge.generated.h"

class UTraversalMovesComponent;

/**
 * PROJECT GLUE between TraversalMoves and ZeroGravity: a body that floats (Zero Gravity Movement,
 * response Float, in a weightless area) does no traversal move. The floating controls (push off,
 * grab, thrusters) do the job there.
 * Losing gravity while on a ladder or hanging from a ledge lets go at once (those moves hold the
 * body in a custom movement mode, which zero gravity respects): the body then floats. Lying down
 * ends too. Clinging bodies (Response Cling) keep their moves.
 * Disable this plugin and a ladder keeps its climber even without gravity.
 */
UCLASS()
class TRAVERSALMOVESZEROGRAVITYBRIDGE_API UTraversalMovesZeroGravityBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** True if the zero gravity owns this character's body now (or would, were it not holding on). */
	static bool IsBodyWeightless(const UTraversalMovesComponent& Component);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
};
