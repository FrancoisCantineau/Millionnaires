#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RemoteHeldController.generated.h"

class UCableComponent;
class UStaticMeshComponent;

/**
 * The controller in the player's hands while driving: a small box with a stick that tilts with
 * the move input, a cable running to the port. Built from engine shapes so it works without
 * art; make a Blueprint child with real meshes (keep the component names) and set it as the
 * operator's Held Controller Class. Hands holding it come with first-person animations later.
 */
UCLASS()
class REMOTEOPERATION_API ARemoteHeldController : public AActor
{
	GENERATED_BODY()

public:
	ARemoteHeldController();

	virtual void Tick(float DeltaSeconds) override;

	/** Stick tilt (-1..1, X right, Y forward). */
	UFUNCTION(BlueprintCallable, Category = "Remote Controller")
	void SetStickInput(FVector2D Input) { StickTarget = Input; }

	/** Runs the cable to End (the port, or the machine). Null hides it. */
	UFUNCTION(BlueprintCallable, Category = "Remote Controller")
	void AttachCableTo(USceneComponent* End);

	/** Called when a button is pressed (a click, a light). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Remote Controller")
	void OnButtonPressed();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Controller")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Controller")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Controller")
	TObjectPtr<USceneComponent> StickPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Controller")
	TObjectPtr<UStaticMeshComponent> Stick;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Controller")
	TObjectPtr<UCableComponent> Cable;

	/** Stick tilt at full input (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Remote Controller")
	float MaxTilt = 22.0f;

	/** Slack added to the straight distance to the port (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Remote Controller")
	float CableSlack = 60.0f;

private:
	FVector2D StickTarget = FVector2D::ZeroVector;
	FVector2D StickCurrent = FVector2D::ZeroVector;
};
