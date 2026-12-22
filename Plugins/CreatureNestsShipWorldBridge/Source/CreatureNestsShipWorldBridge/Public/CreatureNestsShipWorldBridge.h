#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "CreatureNestsShipWorldBridge.generated.h"

class UCreatureNestSubsystem;

/**
 * Ship incidents -> nests (works on abstract nests too, level loaded or not):
 *  - while an incident cuts the lights of a zone (power cut...), its nests grow DarkGrowthMultiplier
 *    times faster: a zone left in the dark rots;
 *  - every game hour, a fire incident burns the nests of its zone (Nest.Damage.Fire,
 *    FireDamagePerHour x severity 1/2/3): a fire can be let burn on purpose.
 * Tuning in DefaultGame.ini, section [/Script/CreatureNestsShipWorldBridge.CreatureNestsShipWorldBridge].
 */
UCLASS(Config = Game)
class CREATURENESTSSHIPWORLDBRIDGE_API UCreatureNestsShipWorldBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UPROPERTY(Config)
	float DarkGrowthMultiplier = 1.6f;

	/** Incident type that burns nests (child tags too). */
	UPROPERTY(Config)
	FName FireIncidentTag = TEXT("Incident.Fire");

	/** Fire damage per game hour on each nest of a burning zone, at Minor severity. */
	UPROPERTY(Config)
	float FireDamagePerHour = 60.f;

private:
	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentsRestored();

	UFUNCTION()
	void HandleHourChanged(int32 NewHour, int32 Day);

	void RefreshDarkZones();

	TWeakObjectPtr<UCreatureNestSubsystem> BoundNests;
	TWeakObjectPtr<UIncidentManager> BoundIncidents;
	TSet<FGameplayTag> DarkZones;
	bool bClockBound = false;
};
