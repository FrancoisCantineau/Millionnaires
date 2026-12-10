#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "PassageCrawlVolume.generated.h"

class UBoxComponent;

/**
 * A duct or crawl space: characters with a UPassageCrawlComponent crawl while inside.
 * Scale the box to the duct and let it stick out ~50 cm past each mouth, where there is still
 * room to stand: the character lowers itself there before going in.
 * Several volumes can chain along a bending duct.
 */
UCLASS(Blueprintable)
class PASSAGES_API APassageCrawlVolume : public AActor
{
	GENERATED_BODY()

public:
	APassageCrawlVolume();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crawl")
	TObjectPtr<UBoxComponent> Box;

	/** Capsule half-height here (cm). 0 = the component's own. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crawl", meta = (ClampMin = "0.0"))
	float HalfHeightOverride = 0.f;

	/** Speed here (cm/s). 0 = the component's own. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crawl", meta = (ClampMin = "0.0"))
	float SpeedOverride = 0.f;

	/** Knocks are this much louder here (thin sheet metal 1.5, concrete crawl space 0.5). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crawl", meta = (ClampMin = "0.0"))
	float NoiseMultiplier = 1.f;

	/** Zone of the duct (maps, creatures' territories). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crawl", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	/** Duct network it belongs to (same names as the hatches' VentNetwork). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crawl")
	FName VentNetwork;

protected:
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;
};
