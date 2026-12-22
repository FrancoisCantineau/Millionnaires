#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "AtmosphereZoneBridge.generated.h"

class AAmbienceZoneVolume;
class AZoneVolume;
class UAmbienceProfile;

/** The ambience of a zone and of its child zones that have no line of their own. */
USTRUCT()
struct ATMOSPHEREZONEBRIDGE_API FAtmosphereZoneAmbience
{
	GENERATED_BODY()

	UPROPERTY()
	FGameplayTag Zone;

	UPROPERTY()
	TSoftObjectPtr<UAmbienceProfile> Profile;

	/** Without power. Empty = Profile keeps playing. */
	UPROPERTY()
	TSoftObjectPtr<UAmbienceProfile> UnpoweredProfile;
};

/**
 * Zone volumes -> ambiences: each AZoneVolume gets an ambience volume of the same shape at runtime,
 * with the profile the config gives to its zone (the most precise line wins). Power cuts are
 * handled by Atmosphere as for any ambience volume.
 * Ambience volumes placed by hand keep the last word: these have a lower priority.
 * Tuning in DefaultGame.ini, section [/Script/AtmosphereZoneBridge.AtmosphereZoneBridge].
 */
UCLASS(Config = Game)
class ATMOSPHEREZONEBRIDGE_API UAtmosphereZoneBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	UPROPERTY(Config)
	TArray<FAtmosphereZoneAmbience> Ambiences;

	/** Added to the zone volume's own priority. */
	UPROPERTY(Config)
	int32 PriorityOffset = -1000;

	/** Seconds between two looks for zone volumes of levels streamed in or out. */
	UPROPERTY(Config)
	float RefreshSeconds = 2.f;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Refresh();
	const FAtmosphereZoneAmbience* FindAmbience(const FGameplayTag& Zone) const;
	AAmbienceZoneVolume* SpawnFor(const AZoneVolume& Zone, const FAtmosphereZoneAmbience& Ambience) const;

	TMap<TWeakObjectPtr<AZoneVolume>, TWeakObjectPtr<AAmbienceZoneVolume>> Mirrors;
	FTimerHandle RefreshTimer;
};
