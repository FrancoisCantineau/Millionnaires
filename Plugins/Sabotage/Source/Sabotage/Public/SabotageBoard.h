#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionInterface.h"
#include "SabotageTypes.h"
#include "SabotageBoard.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * The evidence board of the control room: facts, alibis, testimonies, notes, suspects. Shows them
 * on a text render (works without any widget); a widget can bind OnBoardOpened instead.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Sabotage Evidence Board"))
class SABOTAGE_API ASabotageBoard : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	ASabotageBoard();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board")
	TObjectPtr<UTextRenderComponent> Text;

	UFUNCTION(BlueprintCallable, Category = "Board")
	void Refresh();

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** A widget opens here (else the board text is printed as debug text). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Board")
	void OnBoardOpened(AActor* Viewer);

	UFUNCTION()
	void HandleCaseChanged();
};

/**
 * A suspect's card pinned on the board: shows its name and status; interacting twice within a few
 * seconds accuses it (the first press asks for confirmation). No widget needed.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Sabotage Suspect Card"))
class SABOTAGE_API ASabotageSuspectCard : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	ASabotageSuspectCard();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Card")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Card")
	TObjectPtr<UTextRenderComponent> Text;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FName SuspectId;

	/** Seconds the confirmation stays armed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card", meta = (ClampMin = "0.5"))
	float ConfirmSeconds = 4.f;

	UFUNCTION(BlueprintCallable, Category = "Card")
	void Refresh();

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Blueprint hook: cross the card, light it up... */
	UFUNCTION(BlueprintImplementableEvent, Category = "Card")
	void OnStatusChanged(ESabotageSuspectStatus NewStatus);

	UFUNCTION()
	void HandleCaseChanged();

private:
	double ArmedUntil = -1.0;
	ESabotageSuspectStatus LastStatus = ESabotageSuspectStatus::Unknown;
};
