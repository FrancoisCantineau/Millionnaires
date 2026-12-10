#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "AmbienceProfile.generated.h"

class USoundBase;
class USoundAttenuation;

/** A looping 2D layer of the soundscape (ventilation hum, hull groan, low drone, heartbeat...). */
USTRUCT(BlueprintType)
struct ATMOSPHERE_API FAmbienceBedLayer
{
	GENERATED_BODY()

	/** Must loop. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience")
	TObjectPtr<USoundBase> Sound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.0", ClampMax = "4.0"))
	float Volume = 0.6f;

	/** The layer is heard while the smoothed tension is in [X, Y], fading in and out over
	 *  TensionFade around those edges. (0, 1) = always. A heartbeat: (0.55, 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience")
	FVector2D TensionRange = FVector2D(0.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float TensionFade = 0.15f;

	/** Pitch at tension 1 (1 = unchanged). A heartbeat speeding up: 1.3. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.2", ClampMax = "3.0"))
	float PitchAtMaxTension = 1.f;

	/** Dropped to silence while the pacing is at its Peak (the silence before the scream). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience")
	bool bDuckDuringPeak = false;
};

/** Where a scare sound comes from, relative to the listener. */
UENUM(BlueprintType)
enum class EAmbienceScarePlacement : uint8
{
	/** Anywhere around, on a horizontal ring. */
	Around,
	/** In the listener's back (out of view). */
	Behind,
	/** Left or right, at ear level. */
	Side,
	/** In the ceiling / vents. */
	Above,
	/** Under the floor (decks below, pipes). */
	Below,
	/** Far away down the ship (a door slamming two decks away). */
	Distant,
	/** On the listener itself, 2D (a whisper, a ringing). */
	Listener
};

/** An occasional sound that unsettles: creak, knock, distant door, footsteps in a vent... */
USTRUCT(BlueprintType)
struct ATMOSPHERE_API FAmbienceScare
{
	GENERATED_BODY()

	/** For scripts (UAmbienceDirectorSubsystem::TriggerScare) and debug. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare")
	FName Name;

	/** Optional: a scare may only send commands (EventTags) to the lights or speakers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare")
	TObjectPtr<USoundBase> Sound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	/** Only picked while the smoothed tension is in [X, Y]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare")
	FVector2D TensionRange = FVector2D(0.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare")
	EAmbienceScarePlacement Placement = EAmbienceScarePlacement::Around;

	/** Distance from the listener (cm), random in [X, Y]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare")
	FVector2D Distance = FVector2D(600.f, 1500.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare")
	FVector2D VolumeRange = FVector2D(0.7f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare")
	FVector2D PitchRange = FVector2D(0.9f, 1.1f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare")
	TObjectPtr<USoundAttenuation> Attenuation = nullptr;

	/** This scare cannot come back before (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare", meta = (ClampMin = "0.0"))
	float Cooldown = 60.f;

	/** Tension added when it plays (scares feed the fear a little). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TensionImpulse = 0.05f;

	/** Also allowed during the forced calm after a peak (soft sounds only). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare")
	bool bAllowedWhileRelaxing = false;

	/** Commands for other systems, published with Event.Atmosphere.Scare (AdditionalTags) and
	 *  each on its own (Location = scare location): Atmosphere.Scare.LightSputter... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare")
	FGameplayTagContainer EventTags;

	/** Passed as the event Payload (e.g. the sound a speaker should glitch with). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scare")
	TObjectPtr<UObject> EventPayload = nullptr;
};

/**
 * The sound of one kind of place: crew corridor, luxury deck, engine room, flooded hold...
 * Assigned to AAmbienceZoneVolume (and a default one in Project Settings > Atmosphere).
 *
 * Realism rules of thumb for a ship that is "alive" and wrong:
 *  - always a bed (ventilation, hull hum): total silence only during power cuts, and then it
 *    is the most frightening sound of all (use UnpoweredProfile on the volume);
 *  - scares are rare when calm and more frequent with tension, never during the forced calm;
 *  - place them where the player is NOT looking (Behind, Above, Below).
 */
UCLASS(BlueprintType)
class ATMOSPHERE_API UAmbienceProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Beds")
	TArray<FAmbienceBedLayer> Beds;

	/** Seconds to crossfade beds when entering a zone with another profile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Beds", meta = (ClampMin = "0.0"))
	float CrossfadeSeconds = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scares")
	TArray<FAmbienceScare> Scares;

	/** Seconds between two scares when calm (random in [X, Y]). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scares")
	FVector2D ScareIntervalCalm = FVector2D(45.f, 90.f);

	/** Seconds between two scares at full tension (random in [X, Y]). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scares")
	FVector2D ScareIntervalTense = FVector2D(12.f, 25.f);
};
