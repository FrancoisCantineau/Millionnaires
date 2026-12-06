#pragma once

#include "CoreMinimal.h"
#include "InputActionValue.h"
#include "Interfaces/InputReceiverInterface.h"
#include "MillionnairesCharacter.h"
#include "MillionnairePlayerBase.generated.h"

class UContextDataAsset;

/**
 * The first-person player. Only the basics live here: body and camera, movement verbs, crouch,
 * and the default context.
 *
 * Every feature is a component added in the Blueprint (BP_MillionnairePlayerBase): interaction,
 * inventories, flashlight, traversal, input challenge... Input received from the context router
 * is first used for the basic verbs, then forwarded to every component implementing
 * IInputReceiverInterface, so a feature reacts to its own input tag without the player knowing it.
 * Remove a component (or disable its plugin) and the feature is gone, nothing else to change.
 */
UCLASS()
class MILLIONNAIRES_API AMillionnairePlayerBase : public AMillionnairesCharacter, public IInputReceiverInterface
{
	GENERATED_BODY()

public:
	AMillionnairePlayerBase();

	virtual void BeginPlay() override;

	//~ IInputReceiverInterface
	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoMove(float Right, float Forward);

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoAim(float Yaw, float Pitch);

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpStart();

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpEnd();

protected:
	/** Context pushed at BeginPlay (walking around, its input mapping and camera). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Context")
	TObjectPtr<UContextDataAsset> DefaultContextData;

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/** Sends the input to every component of this pawn implementing IInputReceiverInterface. */
	void ForwardInputToComponents(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent);
};
