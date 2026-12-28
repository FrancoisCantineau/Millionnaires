#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "ApexCreatureLampBridge.generated.h"

class ALightBase;
class UApexCreatureSubsystem;
class ULightComponent;

/**
 * Apex creature -> placed lamps (ALightBase):
 *  - near it, or around the player during the omens, lamps surge: brighter, in slow waves, never
 *    dimmer (the Stalker makes them sputter, this one overfeeds them);
 *  - a lamp it drank dies for a while (DrunkSeconds);
 *  - a level without zone volumes still has zones: the player's zone is the one of the nearest lamp.
 * Lamps with Allow Ambient Effects off never surge nor die, and flickering lamps never surge.
 * Tuning in DefaultGame.ini, section [/Script/ApexCreatureShipWorldBridge.ApexCreatureLampBridge].
 */
UCLASS(Config = Game)
class APEXCREATURESHIPWORLDBRIDGE_API UApexCreatureLampBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Lamps this close to the player and to the creature surge (cm). */
	UPROPERTY(Config)
	float SurgeRadius = 2000.f;

	/** Extra intensity at full presence (1.5 = two and a half times as bright). */
	UPROPERTY(Config)
	float SurgeBoost = 1.5f;

	/** Seconds of one wave. */
	UPROPERTY(Config)
	float SurgePeriod = 5.f;

	/** How long a drunk lamp stays dead (random in range). */
	UPROPERTY(Config)
	FVector2D DrunkSeconds = FVector2D(40.f, 80.f);

	/** Lamps this close to the drunk one die with it (cm). */
	UPROPERTY(Config)
	float DrunkRadius = 250.f;

	/** The nearest lamp names the player's zone within this distance (cm). 0 = never. */
	UPROPERTY(Config)
	float ZoneFromLampRadius = 2500.f;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FSurge
	{
		TWeakObjectPtr<ULightComponent> Light;
		float Base = 0.f;
	};

	void CollectLamps();
	void Update();
	void RestoreAll();
	void HandleDrank(const FVector& Location, float Amount);
	FGameplayTag FindZoneFromLamps(const FVector& Location) const;

	TWeakObjectPtr<UApexCreatureSubsystem> Apex;
	TArray<TWeakObjectPtr<ALightBase>> Lamps;
	TMap<TWeakObjectPtr<ALightBase>, FSurge> Surges;
	FDelegateHandle DrankHandle;
	FTimerHandle UpdateTimer;
	FTimerHandle CollectTimer;
};
