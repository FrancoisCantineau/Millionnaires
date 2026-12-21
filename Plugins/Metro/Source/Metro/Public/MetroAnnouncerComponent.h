#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "MetroTypes.h"
#include "MetroAnnouncerComponent.generated.h"

class USoundAttenuation;
class USoundBase;

/**
 * A platform speaker. Add one or more to a station (AMetroStation with a StationId), placed where
 * the loudspeakers are: they play the chime then the voice of every announcement heard at that
 * station, as long as the station has power.
 */
UCLASS(ClassGroup = (Metro), meta = (BlueprintSpawnableComponent))
class METRO_API UMetroAnnouncerComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UMetroAnnouncerComponent();

	/** Chime played before each announcement when the station has none (settings default otherwise). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metro")
	TSoftObjectPtr<USoundBase> ChimeOverride;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metro")
	TObjectPtr<USoundAttenuation> Attenuation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metro", meta = (ClampMin = "0.0"))
	float VolumeMultiplier = 1.f;

	/** Seconds between the chime and the voice when the chime's length is unknown. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metro", meta = (ClampMin = "0.0"))
	float GapAfterChime = 0.3f;

	/** Plays the chime, then the voice (if any). */
	UFUNCTION(BlueprintCallable, Category = "Metro")
	void PlayAnnouncement(const FMetroAnnouncement& Announcement);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	FTimerHandle VoiceTimer;

	void PlaySound(USoundBase* Sound);
};
