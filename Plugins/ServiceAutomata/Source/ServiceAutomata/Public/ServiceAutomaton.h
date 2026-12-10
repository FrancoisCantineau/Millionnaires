#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InteractionInterface.h"
#include "ServiceAutomaton.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UServiceAutomatonComponent;

/**
 * A walking service robot ready to place: a character driven by a plain AI controller (needs a
 * NavMesh), with the automaton component, a status light and a small screen for its lines.
 * Give it a profile, then its look in a Blueprint child: a skeletal mesh, or static meshes on
 * BodyMesh (wheeled cleaners and drones need no animation). Using it = using its component.
 */
UCLASS(Blueprintable)
class SERVICEAUTOMATA_API AServiceAutomaton : public ACharacter, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AServiceAutomaton(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<UServiceAutomatonComponent> Service;

	/** Static body for robots without skeleton (empty by default). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** Tagged ServiceLight: goes out without power, amber when broken. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<UPointLightComponent> StatusLight;

	/** Tagged ServiceSpeech: shows its lines (a face screen). Hide it if subtitles are elsewhere. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<UTextRenderComponent> SpeechText;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;
};
