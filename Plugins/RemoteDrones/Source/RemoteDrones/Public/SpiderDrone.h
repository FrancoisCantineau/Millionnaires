#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "RemoteMachineInterface.h"
#include "SpiderDrone.generated.h"

class UCameraComponent;
class URemoteOperableComponent;
class USoundBase;
class USphereComponent;
class USpiderLegsComponent;
class USpotLightComponent;
class UStaticMeshComponent;
class USurfaceCrawlerMovementComponent;

/**
 * Remote spider drone: a 24 cm body on six procedural legs that walks on floors, walls and
 * ceilings and fits in ducts. Camera at the front (the feed), a lamp, and the abilities Use,
 * Grab, Lamp, Scan, Lure, Hop (change them on the Operable component). Left without power
 * (battery dead, destroyed), it lets go and falls: a drone dead on a ceiling ends up on the floor.
 *
 * Place it where it should dock (it charges there). Built from engine shapes: make a Blueprint
 * child to give it real meshes and sounds.
 */
UCLASS()
class REMOTEDRONES_API ASpiderDrone : public APawn, public IRemoteMachineInterface
{
	GENERATED_BODY()

public:
	ASpiderDrone();

	virtual void BeginPlay() override;
	virtual UPawnMovementComponent* GetMovementComponent() const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spider Drone")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spider Drone")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spider Drone")
	TObjectPtr<USpiderLegsComponent> Legs;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spider Drone")
	TObjectPtr<UCameraComponent> FeedCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spider Drone")
	TObjectPtr<USpotLightComponent> Lamp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spider Drone")
	TObjectPtr<USurfaceCrawlerMovementComponent> Movement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spider Drone")
	TObjectPtr<URemoteOperableComponent> Operable;

	/** Camera pitch limits (degrees, relative to the body). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spider Drone")
	FVector2D CameraPitchRange = FVector2D(-70.0f, 70.0f);

	/** Played at each foot touching down (quiet ticking). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spider Drone|Sound")
	TObjectPtr<USoundBase> FootstepSound;

	/** AI hearing of the steps (0 = silent for AI). Heard through AActor::MakeNoise. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spider Drone|Sound", meta = (ClampMin = "0"))
	float StepNoiseLoudness = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spider Drone|Sound", meta = (ClampMin = "0"))
	float StepNoiseRange = 500.0f;

	// IRemoteMachineInterface
	virtual bool RemoteMove_Implementation(FVector2D Input, bool bSteer, float DeltaTime) override;
	virtual bool RemoteLook_Implementation(FVector2D DegreesInput) override;
	virtual void RemoteJump_Implementation() override;
	virtual void RemotePowerChanged_Implementation(bool bPowered, bool bDestroyed) override;

private:
	UFUNCTION()
	void HandleFootDown(FVector FootLocation);

	float CameraPitch = 0.0f;
	double LastStepSound = 0.0;
};

/**
 * Small remote cart driven by sight: no camera by default (tick Has Camera on its Operable
 * component to give it one), stays on the floor and takes slopes, falls off ledges. Left/right
 * always steers. Abilities: Lamp (headlight), Lure (horn).
 */
UCLASS()
class REMOTEDRONES_API ARemoteCart : public APawn, public IRemoteMachineInterface
{
	GENERATED_BODY()

public:
	ARemoteCart();

	virtual void Tick(float DeltaSeconds) override;
	virtual UPawnMovementComponent* GetMovementComponent() const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Cart")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Cart")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Cart")
	TArray<TObjectPtr<UStaticMeshComponent>> Wheels;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Cart")
	TObjectPtr<UCameraComponent> FeedCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Cart")
	TObjectPtr<USpotLightComponent> Headlight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Cart")
	TObjectPtr<USurfaceCrawlerMovementComponent> Movement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Remote Cart")
	TObjectPtr<URemoteOperableComponent> Operable;

	/** Wheel radius for the spin (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Remote Cart", meta = (ClampMin = "1"))
	float WheelRadius = 7.0f;

	// IRemoteMachineInterface
	virtual bool RemoteMove_Implementation(FVector2D Input, bool bSteer, float DeltaTime) override;
	virtual bool RemoteLook_Implementation(FVector2D DegreesInput) override;
	virtual void RemoteJump_Implementation() override;
	virtual void RemotePowerChanged_Implementation(bool bPowered, bool bDestroyed) override;

private:
	float WheelAngle = 0.0f;
};
