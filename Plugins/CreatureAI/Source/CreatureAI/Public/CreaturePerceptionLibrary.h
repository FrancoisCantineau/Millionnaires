#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CreatureTypes.h"
#include "CreaturePerceptionLibrary.generated.h"

/** Perception rules shared by the brain, BT nodes and EQS tests. */
UCLASS()
class CREATUREAI_API UCreaturePerceptionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Does the player make out the creature, given what the camera sees of it and the light on it? */
	UFUNCTION(BlueprintPure, Category = "Creature|Perception")
	static bool IsCreatureNoticeable(const FActorViewInfo& View, float CreatureIlluminance, const FCreatureSenses& Senses);

	/** Full check: Player's camera, walls, distance and the light on Creature. */
	UFUNCTION(BlueprintCallable, Category = "Creature|Perception")
	static bool IsCreatureSeenByPlayer(AActor* Creature, AActor* Player, const FCreatureSenses& Senses);

	/** Does Actor carry a lit light (flashlight on, glowing item)? */
	UFUNCTION(BlueprintPure, Category = "Creature|Perception")
	static bool DoesActorCarryLight(const AActor* Actor);
};
