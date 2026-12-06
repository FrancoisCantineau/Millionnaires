#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Interfaces/InputReceiverInterface.h"
#include "InteractionComponent.generated.h"

class UInteractionWidget;

DECLARE_DELEGATE_RetVal(bool, FCanInteractDelegate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInteractionFocusChanged, AActor*, NewFocusedActor, AActor*, PreviousFocusedActor);

/**
 * Lets its owner (usually the player pawn) interact with what it looks at.
 *
 * - Sphere-traces from the owner's camera every CheckInterval and keeps the closest actor that
 *   implements IInteractionInterface "in focus".
 * - Reacts to the InteractInputTag input on its own (IInputReceiverInterface): the pawn only has
 *   to forward its input to its components, it does not need to know this component exists.
 * - Shows / hides / updates its own prompt widget (PromptWidgetClass) for the local player.
 * - Respects blocked actions: if anything on the owner implementing IActionGateInterface blocks
 *   InteractInputTag (for example ContextFramework's UActionComponent), nothing is focused.
 *
 * Add it to the pawn in Blueprint. Remove it (or disable the plugin) and the game simply has
 * no interaction.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class INTERACTIONSYSTEM_API UInteractionComponent : public UActorComponent, public IInputReceiverInterface
{
	GENERATED_BODY()

public:
	UInteractionComponent();

	/** Distance for interaction raycast */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	float InteractionDistance = 300.0f;

	/** Radius for sphere trace */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	float InteractionRadius = 50.0f;

	/** Update rate for checking interactable objects (in seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	float CheckInterval = 0.1f;

	/** Input tag that triggers Interact() when the owner forwards its input here. Also used as
	 *  the action tag asked to IActionGateInterface. Defaults to Action.Interact. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FGameplayTag InteractInputTag;

	/** Prompt shown while something is in focus. Leave empty for no prompt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|UI")
	TSubclassOf<UInteractionWidget> PromptWidgetClass;

	/** Show debug lines for interaction trace */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Debug")
	bool bShowDebugTrace = false;

	/** Optional extra C++ condition (on top of IActionGateInterface). */
	FCanInteractDelegate CanInteractDelegate;

	/** Fired when the focused actor changes (either may be null). */
	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnInteractionFocusChanged OnFocusChanged;

	/** Perform interaction with focused object */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void Interact();

	/** Get currently focused interactable actor */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	AActor* GetFocusedActor() const { return FocusedActor; }

	/** Get interaction text from focused actor */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	FText GetFocusedInteractionText() const;

	/** Check if there's an interactable object in focus */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	bool HasFocusedActor() const { return FocusedActor != nullptr; }

	//~ IInputReceiverInterface
	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<AActor> FocusedActor;

	UPROPERTY(Transient)
	TObjectPtr<UInteractionWidget> PromptWidget;

	float CheckTimer = 0.0f;
	FInputPressFilter InteractPress;

	bool CanInteractNow() const;
	void CheckForInteractables();
	void SetFocusedActor(AActor* NewFocus);
	void RefreshPrompt();
	bool GetCameraViewPoint(FVector& OutLocation, FVector& OutDirection) const;
};
