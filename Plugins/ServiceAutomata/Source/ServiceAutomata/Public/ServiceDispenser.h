#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionInterface.h"
#include "ServiceDispenser.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UServiceAutomatonComponent;

/**
 * A machine that serves without moving: water fountain, coffee machine, snack or drug dispenser,
 * a bartender arm fixed behind the counter. Same automaton component as the robots (requests,
 * power, malfunction, saved uses). Using the body = its first request; add request buttons
 * (UServiceRequestButtonComponent) for a menu.
 */
UCLASS(Blueprintable)
class SERVICEAUTOMATA_API AServiceDispenser : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AServiceDispenser();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<USceneComponent> Root;

	/** The art comes from a Blueprint child: no default mesh. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<UServiceAutomatonComponent> Service;

	/** Tagged ServiceLight. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<UPointLightComponent> StatusLight;

	/** Tagged ServiceSpeech: its screen. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<UTextRenderComponent> ScreenText;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;
};
