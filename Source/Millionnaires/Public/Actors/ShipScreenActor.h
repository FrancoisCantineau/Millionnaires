#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionInterface.h"
#include "Interfaces/InputReceiverInterface.h"
#include "ShipScreenActor.generated.h"

class UContextDataAsset;
class UStaticMeshComponent;
class UUserWidget;
class UWidgetComponent;

/**
 * A screen of the ship showing a widget in the world. Interacting with it pushes ContextDataAsset
 * on the interactor (camera snapped to CameraViewPoint, looking at the widget) so the player can
 * use the screen. While in use, the context's input (its input mapping) is forwarded to the
 * screen's widget when the widget takes input (IInputReceiverInterface, e.g. the Deck Map Screen).
 */
UCLASS()
class MILLIONNAIRES_API AShipScreenActor : public AActor, public IInteractionInterface, public IInputReceiverInterface
{
	GENERATED_BODY()

public:
	AShipScreenActor();

	UFUNCTION(BlueprintCallable, Category = "Screen")
	void SetScreenWidget(UUserWidget* InWidget);

	/** Widget shown on the screen (null before it is created). */
	UFUNCTION(BlueprintPure, Category = "Screen")
	UUserWidget* GetScreenWidget() const;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

	//~ IInputReceiverInterface
	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category = "Screen")
	TObjectPtr<UStaticMeshComponent> ScreenMesh;

	UPROPERTY(VisibleAnywhere, Category = "Screen")
	TObjectPtr<UWidgetComponent> WidgetComponent;

	UPROPERTY(VisibleAnywhere, Category = "Screen")
	TObjectPtr<USceneComponent> CameraViewPoint;

	/** Widget shown on the screen, created WidgetInitDelay seconds after BeginPlay. */
	UPROPERTY(EditAnywhere, Category = "Screen")
	TSubclassOf<UUserWidget> DefaultWidgetClass;

	/** Delay before creating DefaultWidgetClass (lets the systems the widget reads start first). */
	UPROPERTY(EditAnywhere, Category = "Screen", meta = (ClampMin = "0.0"))
	float WidgetInitDelay = 2.0f;

	/**
	 * Renders the widget this many times sharper without changing the screen's size in the world
	 * (draw size x Scale, component scale / Scale on its face). 3 = a 512x256 screen drawn at 1536x768.
	 */
	UPROPERTY(EditAnywhere, Category = "Screen", meta = (ClampMin = "1.0", ClampMax = "8.0"))
	float ResolutionScale = 1.f;

	/** Context pushed on the interactor while using the screen. */
	UPROPERTY(EditAnywhere, Category = "Screen")
	TObjectPtr<UContextDataAsset> ContextDataAsset;

private:
	void InitDefaultWidget();

	FTimerHandle WidgetInitTimer;
};
