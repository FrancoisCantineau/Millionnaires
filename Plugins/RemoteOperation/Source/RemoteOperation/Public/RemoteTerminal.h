#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionInterface.h"
#include "RemoteTerminal.generated.h"

class UCameraComponent;
class UMaterialInterface;
class URemoteLinkPortComponent;
class UStaticMeshComponent;

/**
 * A console with a screen and a port: interact to plug the controller in and drive the machines
 * of its port (Port > Machines). The screen shows the feed; the screen view frames it through
 * ViewCamera. Built from engine shapes: make a Blueprint child with the real console mesh and
 * move Screen / ViewCamera / Port onto it. ScreenMaterial needs a texture parameter (Screen
 * Texture Parameter) plugged into Emissive; Content/Python/remote_operation_setup.py makes one.
 */
UCLASS()
class REMOTEOPERATION_API ARemoteTerminal : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	ARemoteTerminal();

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Terminal")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Terminal")
	TObjectPtr<UStaticMeshComponent> Console;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Terminal")
	TObjectPtr<UStaticMeshComponent> Screen;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Terminal")
	TObjectPtr<URemoteLinkPortComponent> Port;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Terminal")
	TObjectPtr<UCameraComponent> ViewCamera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Terminal")
	TObjectPtr<UMaterialInterface> ScreenMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Terminal")
	int32 ScreenMaterialIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Terminal")
	FName ScreenTextureParameter = TEXT("Feed");

	/** Name in prompts ("Remote control station"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Terminal")
	FText TerminalName;

	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;
};
