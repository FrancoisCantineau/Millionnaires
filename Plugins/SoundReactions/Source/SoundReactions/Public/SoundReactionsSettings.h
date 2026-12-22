#pragma once

#include "CoreMinimal.h"
#include "Chaos/ChaosEngineInterface.h"
#include "Engine/DeveloperSettings.h"
#include "SoundReactionsSettings.generated.h"

class USoundReactionSet;

/** Project Settings > Game > Sound Reactions. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Sound Reactions"))
class SOUNDREACTIONS_API USoundReactionsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TArray<TSoftObjectPtr<USoundReactionSet>> Sets;

	UPROPERTY(Config, EditAnywhere, Category = "Sounds", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float MasterVolume = 1.f;

	/** Fill the empty sound slots of actors with the sets' Slot Defaults. */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	bool bFillEmptySlots = true;

	/** Audible distance (cm) of voices by Id, without touching the sets. 0 = that voice is off. */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TMap<FName, float> VoiceDistances;

	/** Events are ignored for this long after the level starts (a loaded save replays many). */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds", meta = (ClampMin = "0.0"))
	float QuietStartSeconds = 1.f;

	/** Actors with this tag keep their empty slots and get no voice. */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	FName IgnoreActorTag = TEXT("NoSoundReactions");

	/** Footstep surface of each physical surface of the project. */
	UPROPERTY(Config, EditAnywhere, Category = "Floors")
	TMap<TEnumAsByte<EPhysicalSurface>, FName> SurfaceNames;

	/** Without a physical surface: a floor whose material or mesh name contains the key is of this
	 *  surface ("Carpet" -> Carpet). Case does not matter. */
	UPROPERTY(Config, EditAnywhere, Category = "Floors")
	TMap<FString, FName> SurfaceKeywords;
};
