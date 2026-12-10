#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "AmbienceZoneVolume.generated.h"

class UAmbienceProfile;
class UBoxComponent;

/**
 * A box of the level with its own soundscape (UAmbienceProfile). The listener's ambience is the
 * one of the highest Priority volume containing the camera (ties: the smallest volume). Nothing
 * collides with it: it is only read.
 *
 * Power: while an incident of the settings' UnpoweringIncidents is active on ZoneTag (or a
 * parent zone), UnpoweredProfile plays instead: the hum stops, the ship goes quiet.
 */
UCLASS()
class ATMOSPHERE_API AAmbienceZoneVolume : public AActor
{
	GENERATED_BODY()

public:
	AAmbienceZoneVolume();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ambience")
	TObjectPtr<UBoxComponent> Bounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience")
	TObjectPtr<UAmbienceProfile> Profile;

	/** Played while this zone has no power. Empty = keep Profile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience")
	TObjectPtr<UAmbienceProfile> UnpoweredProfile;

	/** Ship zone (Zone.*) of this volume, for power cuts and for other systems. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience")
	FGameplayTag ZoneTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience")
	int32 Priority = 0;

	UFUNCTION(BlueprintPure, Category = "Ambience")
	bool ContainsLocation(const FVector& Location) const;

	/** Volume of the box (cm3), to prefer the smaller one at equal priority. */
	float GetBoxVolume() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
