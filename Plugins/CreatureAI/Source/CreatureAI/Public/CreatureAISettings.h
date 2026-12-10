#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CreatureAISettings.generated.h"

class APawn;

/**
 * Project settings of Creature AI (Project Settings > Plugins > Creature AI): pacing of the threat
 * director and the rare signature creature.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Creature AI"))
class CREATUREAI_API UCreatureAISettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UCreatureAISettings();

	static const UCreatureAISettings* Get() { return GetDefault<UCreatureAISettings>(); }

	/** Actor tag put on every creature pawn (the ambience measures threat proximity with it). */
	UPROPERTY(Config, EditAnywhere, Category = "General")
	FName ThreatActorTag = TEXT("Atmosphere.Threat");

	// --- Aggression (0 = shy, 1 = relentless) ---

	/** Aggression at the start of a run. */
	UPROPERTY(Config, EditAnywhere, Category = "Aggression", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BaseAggression = 0.25f;

	/** Added each time the event named PressureEventTag is received (mission escalation). */
	UPROPERTY(Config, EditAnywhere, Category = "Aggression", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AggressionPerPressureStep = 0.2f;

	/** Event that raises the pressure (by name, so no plugin dependency). Empty = none. */
	UPROPERTY(Config, EditAnywhere, Category = "Aggression")
	FName PressureEventTag = TEXT("Event.Mission.PressureRaised");

	/** Events that reset the pressure (mission over). */
	UPROPERTY(Config, EditAnywhere, Category = "Aggression")
	TArray<FName> PressureResetEventTags = { TEXT("Event.Mission.Succeeded"), TEXT("Event.Mission.Failed"), TEXT("Event.Mission.Aborted") };

	/** Added while an ambience peak is running (Event.Atmosphere.Peak until the next Lull). */
	UPROPERTY(Config, EditAnywhere, Category = "Aggression", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PeakAggressionBonus = 0.2f;

	// --- Pacing tokens ---

	/** Seconds between two reveals (any creature) at aggression 0 and 1. */
	UPROPERTY(Config, EditAnywhere, Category = "Pacing")
	FVector2D RevealCooldownRange = FVector2D(45.0f, 12.0f);

	/** Creatures allowed to attack at the same time. */
	UPROPERTY(Config, EditAnywhere, Category = "Pacing", meta = (ClampMin = "1"))
	int32 MaxSimultaneousAttackers = 1;

	/** Seconds between two shadow steps (teleports out of view), any creature. */
	UPROPERTY(Config, EditAnywhere, Category = "Pacing", meta = (ClampMin = "0.0"))
	float ShadowStepCooldown = 8.0f;

	/** During an ambience lull no creature may reveal itself. */
	UPROPERTY(Config, EditAnywhere, Category = "Pacing")
	bool bBlockRevealsDuringLull = true;

	// --- Signature creature ---

	/** Rare creature that can show up anywhere (spawned behind the player, in the dark). Empty = none. */
	UPROPERTY(Config, EditAnywhere, Category = "Signature")
	TSoftClassPtr<APawn> SignatureCreatureClass;

	/** Seconds between two checks. */
	UPROPERTY(Config, EditAnywhere, Category = "Signature", meta = (ClampMin = "1.0"))
	float SignatureCheckInterval = 30.0f;

	/** Chance per check at aggression 0 and 1. */
	UPROPERTY(Config, EditAnywhere, Category = "Signature")
	FVector2D SignatureChanceRange = FVector2D(0.0f, 0.15f);

	/** Minimum seconds between two signature encounters. */
	UPROPERTY(Config, EditAnywhere, Category = "Signature", meta = (ClampMin = "0.0"))
	float SignatureMinInterval = 300.0f;

	/** The signature creature leaves (despawns out of view) after this long. */
	UPROPERTY(Config, EditAnywhere, Category = "Signature", meta = (ClampMin = "5.0"))
	float SignatureLifetime = 90.0f;

	/** Spawn distance from the player. */
	UPROPERTY(Config, EditAnywhere, Category = "Signature")
	FVector2D SignatureSpawnDistance = FVector2D(1200.0f, 2500.0f);
};
