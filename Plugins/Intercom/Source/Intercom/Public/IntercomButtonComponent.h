#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "IntercomButtonComponent.generated.h"

class USoundBase;

UENUM(BlueprintType)
enum class EIntercomButtonAction : uint8
{
	/** Picks up the oldest ringing call. */
	Answer,
	/** Asks Question to the caller on the line. */
	Ask,
	HangUp,
	/** One button that answers when it rings and hangs up when on the line. */
	AnswerOrHangUp
};

/**
 * A physical button of an intercom console: the player looks at it and uses it. Put several on
 * a console Blueprint (answer, one per question, hang up). Hidden box: give it a mesh next to it.
 */
UCLASS(ClassGroup = (Intercom), Blueprintable, meta = (BlueprintSpawnableComponent))
class INTERCOM_API UIntercomButtonComponent : public UBoxComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	UIntercomButtonComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	EIntercomButtonAction Action = EIntercomButtonAction::AnswerOrHangUp;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom", meta = (Categories = "Intercom.Question", EditCondition = "Action == EIntercomButtonAction::Ask"))
	FGameplayTag Question;

	/** Click (played even with no call: the button is mechanical). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	TObjectPtr<USoundBase> PressSound;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;
};
