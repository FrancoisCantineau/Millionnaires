#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "RemoteMachineInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class URemoteMachineInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Optional, on a machine pawn that drives itself its own way (spider drone on walls, cart).
 * Without it, URemoteOperableComponent drives the pawn generically: AddMovementInput along its
 * forward and right, turning by rotating the pawn (or its controller), pitch on its feed camera.
 */
class REMOTEOPERATION_API IRemoteMachineInterface
{
	GENERATED_BODY()

public:
	/**
	 * Move input this frame (X = right, Y = forward, -1..1). bSteer: the operator watches the
	 * machine for real, so X should turn it (RC car) rather than strafe. Return false to let the
	 * component use its generic driving.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Remote Operation")
	bool RemoteMove(FVector2D Input, bool bSteer, float DeltaTime);

	/** Look input this frame in degrees (X = yaw right, Y = pitch up). Return false for the generic look. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Remote Operation")
	bool RemoteLook(FVector2D DegreesInput);

	/** Jump, hop, let go of a wall. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Remote Operation")
	void RemoteJump();

	/** The machine was powered on (linked) or off (unlinked, battery dead, destroyed). Freeze legs, dim lights. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Remote Operation")
	void RemotePowerChanged(bool bPowered, bool bDestroyed);
};
