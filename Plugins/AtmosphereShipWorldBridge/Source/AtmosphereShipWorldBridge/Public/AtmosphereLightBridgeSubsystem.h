#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "AtmosphereLightBridgeSubsystem.generated.h"

class ALightBase;
struct FEventContext;

/**
 * The ship's lamps and speakers take part in the fear:
 *  - Atmosphere.Scare.LightSputter   up to SputterCount lit lamps near the scare sputter;
 *  - Atmosphere.Scare.LightBlackout  lit lamps near the scare die for a few seconds;
 *  - Atmosphere.Scare.LightCascade   lamps die one after the other, from the scare outwards
 *                                    (a corridor going dark towards you);
 *  - Atmosphere.Scare.SpeakerGlitch  the closest speaker plays the scare payload (a sound);
 *  - Event.Threat.Disturb            (CreatureAI) lamps around the targeted player sputter;
 *  - Event.Intercom.Broadcast        (CrewRescue...) every powered speaker plays the payload voice.
 * And it feeds the tension: when no lit lamp is near the listener, "Darkness" is added
 * (UTensionProfile::DarknessTension). Lamps with bAllowAmbientEffects off are left alone.
 */
UCLASS()
class ATMOSPHERESHIPWORLDBRIDGE_API UAtmosphereLightBridgeSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Lamps within this distance of a scare are affected. */
	UPROPERTY(EditAnywhere, Category = "Atmosphere")
	float ScareRadius = 1500.f;

	UPROPERTY(EditAnywhere, Category = "Atmosphere")
	int32 SputterCount = 3;

	UPROPERTY(EditAnywhere, Category = "Atmosphere")
	float CascadeRadius = 3000.f;

	UPROPERTY(EditAnywhere, Category = "Atmosphere")
	float CascadeStepSeconds = 0.22f;

	/** A lit lamp closer than this lights the listener. */
	UPROPERTY(EditAnywhere, Category = "Atmosphere")
	float LightReach = 900.f;

	/** Below this amount of light the listener is "in the dark". */
	UPROPERTY(EditAnywhere, Category = "Atmosphere")
	float DarknessThreshold = 0.2f;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	TArray<TPair<FGameplayTag, FDelegateHandle>> BusHandles;
	float DarknessTimer = 0.f;

	void HandleScare(const FEventContext& Context, FGameplayTag Command);
	void GatherLitLamps(const FVector& Center, float Radius, TArray<ALightBase*>& OutLamps) const;
	void UpdateDarkness();
};
