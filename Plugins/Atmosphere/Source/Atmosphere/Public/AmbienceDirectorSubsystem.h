#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "AmbienceProfile.h"
#include "AmbienceDirectorSubsystem.generated.h"

class AAmbienceZoneVolume;
class UAudioComponent;
struct FEventContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAmbienceScarePlayed, FName, ScareName, FVector, Location);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAmbienceZoneChanged, AAmbienceZoneVolume*, NewZone);

/**
 * Plays the soundscape around the local player:
 *  - beds of the current ambience (zone volume, unpowered variant, script override or the
 *    default), crossfaded between zones, each layer following the tension;
 *  - scares at intervals shortened by tension, never during the forced calm after a peak,
 *    placed where the player does not look, each with a cooldown;
 *  - scare commands on the event bus for the lights and speakers (see AtmosphereTags).
 *
 * Nothing to place except AAmbienceZoneVolume where the sound must change.
 * Console: atmo.scare [Name], atmo.ambience.debug 0/1.
 */
UCLASS()
class ATMOSPHERE_API UAmbienceDirectorSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	static UAmbienceDirectorSubsystem* Get(const UObject* WorldContext);

	void RegisterVolume(AAmbienceZoneVolume* Volume);
	void UnregisterVolume(AAmbienceZoneVolume* Volume);

	/** Plays the scare called Name of the current ambience (or of Profile if given). */
	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Ambience")
	bool TriggerScare(FName Name, UAmbienceProfile* FromProfile = nullptr);

	/** Plays a random allowed scare of the current ambience now. */
	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Ambience")
	bool TriggerRandomScare();

	/** Plays any scare description now (scripted moments). */
	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Ambience")
	void PlayScare(const FAmbienceScare& Scare);

	/** Forces an ambience over the zones (cinematic, boss room). Null clears it. */
	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Ambience")
	void SetOverrideProfile(UAmbienceProfile* Profile);

	/** Mutes every bed for Seconds (a blackout, the second before a jump scare). */
	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Ambience")
	void SilenceFor(float Seconds, float FadeSeconds = 0.3f);

	/** True while an unpowering incident covers Zone (hierarchical). */
	UFUNCTION(BlueprintPure, Category = "Atmosphere|Ambience")
	bool IsZoneUnpowered(FGameplayTag Zone) const;

	UFUNCTION(BlueprintPure, Category = "Atmosphere|Ambience")
	AAmbienceZoneVolume* GetCurrentZone() const { return CurrentVolume.Get(); }

	UFUNCTION(BlueprintPure, Category = "Atmosphere|Ambience")
	UAmbienceProfile* GetCurrentProfile() const { return CurrentProfile; }

	/** Zone tag of the listener's current volume (empty outside volumes). */
	UFUNCTION(BlueprintPure, Category = "Atmosphere|Ambience")
	FGameplayTag GetCurrentZoneTag() const;

	UPROPERTY(BlueprintAssignable, Category = "Atmosphere|Ambience")
	FOnAmbienceScarePlayed OnScarePlayed;

	UPROPERTY(BlueprintAssignable, Category = "Atmosphere|Ambience")
	FOnAmbienceZoneChanged OnZoneChanged;

	static bool bDebugDraw;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FBedVoice
	{
		TWeakObjectPtr<UAudioComponent> Audio;
		FAmbienceBedLayer Layer;
		float Volume = 0.f;
		/** Fading out for good (zone left). */
		bool bLeaving = false;
	};

	TArray<TWeakObjectPtr<AAmbienceZoneVolume>> Volumes;
	TWeakObjectPtr<AAmbienceZoneVolume> CurrentVolume;

	UPROPERTY(Transient)
	TObjectPtr<UAmbienceProfile> CurrentProfile;

	UPROPERTY(Transient)
	TObjectPtr<UAmbienceProfile> DefaultProfile;

	UPROPERTY(Transient)
	TObjectPtr<UAmbienceProfile> OverrideProfile;

	/** Keeps the bed components alive. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAudioComponent>> BedComponents;

	TArray<FBedVoice> Beds;
	float BedFadeRate = 0.4f;
	float SilenceLeft = 0.f;
	float SilenceFadeRate = 3.f;

	/** Zones each running incident leaves without power (incident id = FEventContext::Name). */
	TMap<FName, FGameplayTagContainer> UnpoweredZones;
	TArray<TPair<FGameplayTag, FDelegateHandle>> BusHandles;

	TMap<FName, double> ScareLastPlayed;
	float ScareCountdown = 30.f;
	float ZoneCheckTimer = 0.f;
	bool bEnabled = true;

	void RefreshZone();
	void SwitchProfile(UAmbienceProfile* NewProfile);
	void UpdateBeds(float DeltaTime);
	void UpdateScares(float DeltaTime);
	void ScheduleNextScare();
	bool PickScare(const UAmbienceProfile* Profile, bool bRespectRules, FName OnlyName, int32& OutIndex) const;
	FName MakeScareKey(const UAmbienceProfile* Profile, int32 Index) const;
	bool ComputeScareLocation(const FAmbienceScare& Scare, FVector& OutLocation) const;
	void HandleIncident(const FEventContext& Context, bool bActive);
	void PublishScare(const FAmbienceScare& Scare, const FVector& Location) const;
	void DrawDebug() const;
};
