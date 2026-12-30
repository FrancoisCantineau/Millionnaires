#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionInterface.h"
#include "ThrowableProp.generated.h"

class APawn;
class AThrowableProp;
class UPrimitiveComponent;
class UStaticMesh;
class UStaticMeshComponent;
class USoundBase;

/** What a throwable is: kept while it is in the pocket, and in the save. */
USTRUCT(BlueprintType)
struct STEALTH_API FThrowableKind
{
	GENERATED_BODY()

	/** Filled when it is picked up. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Throwable")
	TSoftClassPtr<AThrowableProp> Class;

	/** Empty = the mesh of the class (a can). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throwable")
	TSoftObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throwable")
	FVector Scale = FVector(0.07f, 0.07f, 0.12f);

	/** "can", "bottle". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throwable")
	FText DisplayName;

	/** For the AI, when it lands: 0.6 is heard from 15 m by something that hears up to 25. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throwable", meta = (ClampMin = "0.0"))
	float Loudness = 0.6f;

	/** Glass: breaks where it lands, and cannot be thrown again. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throwable")
	bool bBreaks = false;

	/** Empty = whoever plays Event.Stealth.Impact chooses. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throwable")
	TSoftObjectPtr<USoundBase> ImpactSound;

	FText GetName() const;
};

/**
 * Something small to pick up and throw: the noise it makes landing draws attention there, not to who threw it.
 * Place a few by hand where the player will need them.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Throwable Prop"))
class STEALTH_API AThrowableProp : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AThrowableProp();

	static AThrowableProp* SpawnThrown(UWorld& World, const FThrowableKind& InKind, const FTransform& Transform, const FVector& Velocity, APawn* Thrower);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Throwable")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Throwable", meta = (ShowOnlyInnerProperties))
	FThrowableKind Kind;

	void SetKind(const FThrowableKind& NewKind);

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	void ApplyKind();
	void Fly(const FVector& Velocity);

	UFUNCTION()
	void HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	int32 Impacts = 0;
	double LastImpactTime = -1.0;
	bool bBroken = false;
};
