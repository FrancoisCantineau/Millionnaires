#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Interfaces/InputReceiverInterface.h"
#include "OnboardingTypes.h"
#include "OnboardingPlayerComponent.generated.h"

class UOnboardingHintWidget;

/**
 * Add it to the player pawn (Blueprint). It makes the pawn the onboarding's player (conditions,
 * first play scenario), watches the inputs the pawn forwards to its components (proofs such as
 * "pressed the flashlight key") and shows the hint widget.
 */
UCLASS(ClassGroup = (Onboarding), meta = (BlueprintSpawnableComponent))
class ONBOARDING_API UOnboardingPlayerComponent : public UActorComponent, public IInputReceiverInterface
{
	GENERATED_BODY()

public:
	UOnboardingPlayerComponent();

	/** Overrides the project's hint widget class. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Onboarding")
	TSubclassOf<UOnboardingHintWidget> HintWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Onboarding")
	int32 HintWidgetZOrder = 5;

	//~ IInputReceiverInterface
	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

	UFUNCTION(BlueprintPure, Category = "Onboarding")
	UOnboardingHintWidget* GetHintWidget() const { return HintWidget; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleScreenHintChanged(bool bVisible, const FOnboardingScreenHint& Hint);

	bool IsLocallyControlledPawn() const;
	void CreateHintWidget();

	UPROPERTY(Transient)
	TObjectPtr<UOnboardingHintWidget> HintWidget;

	TMap<FGameplayTag, FInputPressFilter> PressFilters;
	bool bPlayerRegistered = false;
};
