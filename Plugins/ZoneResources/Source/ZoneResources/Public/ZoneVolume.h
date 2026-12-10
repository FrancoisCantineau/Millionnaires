#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "ZoneVolume.generated.h"

class UBoxComponent;

/**
 * A box placed in a level that says "this space belongs to Zone X". Anything can then ask which
 * zone it stands in (UZoneResourceSubsystem::FindZoneAtLocation): a locker rolling its loot, the AI,
 * the HUD showing where the player is. Overlapping boxes: highest Priority wins, then the smallest.
 * No collision, no overlap events: queries are geometric and cheap.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Zone Volume"))
class ZONERESOURCES_API AZoneVolume : public AActor
{
	GENERATED_BODY()

public:
	AZoneVolume();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone", meta = (Categories = "Zone"))
	FGameplayTag ZoneTag;

	/** Wins over lower priorities where volumes overlap (a room inside a section). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	int32 Priority = 0;

	UFUNCTION(BlueprintPure, Category = "Zone")
	bool ContainsLocation(const FVector& WorldLocation) const;

	/** Volume of the box in cm3 (used to prefer the smallest overlapping box). */
	float GetBoxVolume() const;

	UBoxComponent* GetBox() const { return Box; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zone")
	TObjectPtr<UBoxComponent> Box;
};
