#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "ServiceRequestButton.generated.h"

class USoundBase;
class UStaticMeshComponent;
class UServiceAutomatonComponent;

/**
 * A physical button that asks an automaton for one request: a drink on the bar's menu card,
 * "Room service" on a cabin's wall panel, "Clean" on a corridor call box. The player looks at
 * the box and uses it. Put several on one actor for a menu.
 *
 * Which automaton: Automaton if set; else the automaton on the same actor; else the nearest
 * powered automaton having Role (it walks to you: room service).
 */
UCLASS(ClassGroup = (Service), Blueprintable, meta = (BlueprintSpawnableComponent))
class SERVICEAUTOMATA_API UServiceRequestButtonComponent : public UBoxComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	UServiceRequestButtonComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service")
	FName RequestId;

	/** A placed automaton (robot or machine). */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Service")
	TObjectPtr<AActor> Automaton;

	/** Used when no automaton is set nor on this actor: the nearest powered one with this role. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service", meta = (Categories = "Service.Role"))
	FGameplayTag Role;

	/** Empty = the request's name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service")
	FText Label;

	/** Click of the button (played even if the automaton is dead: the panel is mechanical). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service")
	TObjectPtr<USoundBase> PressSound;

	UFUNCTION(BlueprintPure, Category = "Service")
	UServiceAutomatonComponent* ResolveAutomaton() const;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;
};

/** A wall call panel (room service, cleaning, a guide): a mesh and one request button. Add more buttons in a Blueprint child. */
UCLASS(Blueprintable)
class SERVICEAUTOMATA_API AServiceCallPanel : public AActor
{
	GENERATED_BODY()

public:
	AServiceCallPanel();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<UStaticMeshComponent> PanelMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<UServiceRequestButtonComponent> Button;
};
