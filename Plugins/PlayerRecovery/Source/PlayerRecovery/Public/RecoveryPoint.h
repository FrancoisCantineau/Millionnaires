#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "RecoveryPoint.generated.h"

class UArrowComponent;
class UBillboardComponent;

/**
 * Where a knocked-out player wakes up (infirmary bed, crew bunk, control room couch).
 * The player is placed at this actor's location, facing its arrow. Place several: the
 * recovery picks the highest Priority among enabled points, then the closest one.
 * Disable a point when its zone is lost (no power, overrun) from Blueprint or a bridge.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Recovery Point"))
class PLAYERRECOVERY_API ARecoveryPoint : public AActor
{
	GENERATED_BODY()

public:
	ARecoveryPoint();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recovery")
	bool bEnabled = true;

	/** Higher wins (infirmary 10, bunk 5, anywhere else 0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recovery")
	int32 Priority = 0;

	/** Zone of the point, for bridges that disable points of a lost zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recovery", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	/** A carried crew body dropped here is saved (infirmary bed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recovery")
	bool bAcceptsBodies = true;

	/** Shown when waking up ("Infirmerie, pont 2"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recovery")
	FText DisplayName;

	/** Called on the point when someone wakes up here (play a monitor beep, open the curtain...). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Recovery")
	void OnSomeoneRecovered(AActor* Who);

	/** Best enabled point for Actor, or null. */
	static ARecoveryPoint* FindBest(const UObject* WorldContext, const FVector& From);

	/** Closest enabled point accepting bodies within Radius of Location, or null. */
	static ARecoveryPoint* FindBodyDropPoint(const UObject* WorldContext, const FVector& Location, float Radius);

protected:
#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UArrowComponent> Arrow;

	UPROPERTY()
	TObjectPtr<UBillboardComponent> Sprite;
#endif
};
