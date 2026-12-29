#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "StealthCreatureBridge.generated.h"

class APawn;
class UCreatureBrainComponent;
class UHidingSpotComponent;
struct FCreatureHeardNoise;
struct FCreatureTargetView;

/** Project Settings > Game > Stealth: Creatures. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Stealth: Creatures"))
class STEALTHCREATUREBRIDGE_API UStealthCreatureSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** A player with no exposure at all is felt from this part of the usual distance. */
	UPROPERTY(Config, EditAnywhere, Category = "Perception", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DarkFeelScale = 0.25f;

	/** The same for sight. */
	UPROPERTY(Config, EditAnywhere, Category = "Perception", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DarkSightScale = 0.45f;

	/** A wall or a shut door in between: noises are this much quieter. */
	UPROPERTY(Config, EditAnywhere, Category = "Hearing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WallScale = 0.5f;

	/** From another deck. */
	UPROPERTY(Config, EditAnywhere, Category = "Hearing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DeckScale = 0.6f;

	UPROPERTY(Config, EditAnywhere, Category = "Hearing", meta = (ClampMin = "0.0", Units = "cm"))
	float DeckHeight = 260.f;

	/** Closer than this nothing is muffled: it breathes on the locker door. */
	UPROPERTY(Config, EditAnywhere, Category = "Hearing", meta = (ClampMin = "0.0", Units = "cm"))
	float CloseDistance = 300.f;

	/** Sees the player hide, or is this close and knows about them: it opens the right door. */
	UPROPERTY(Config, EditAnywhere, Category = "Hiding", meta = (ClampMin = "0.0", Units = "cm"))
	float WitnessDistance = 450.f;

	/** Loses the player near hiding spots: chance that it goes and listens at one of them. */
	UPROPERTY(Config, EditAnywhere, Category = "Hiding", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SearchChance = 0.6f;

	UPROPERTY(Config, EditAnywhere, Category = "Hiding", meta = (ClampMin = "0.0", Units = "cm"))
	float SearchRadius = 800.f;
};

/**
 * Stealth <-> creatures.
 *  - Exposure shortens the distance creatures feel and see the player from; a hidden player is out of reach.
 *  - Walls and decks muffle noises, per creature.
 *  - Every creature that hears goes and looks at noises (Investigate Noise), and searches hiding spots
 *    (Search Hiding Spot, this plugin). An archetype can set its own version of both.
 * La Veilleuse neither hears nor feels: only the lamp and the hiding spots matter to her.
 * Disable this plugin: creatures hear through walls and feel the player whatever they do.
 */
UCLASS()
class STEALTHCREATUREBRIDGE_API UStealthCreatureBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void EquipBrain(UCreatureBrainComponent& Brain);
	void FilterNoise(const UCreatureBrainComponent& Listener, FCreatureHeardNoise& Noise);
	void FilterView(const UCreatureBrainComponent& Creature, const APawn& Target, FCreatureTargetView& View);
	void HandleSpotUsed(UHidingSpotComponent& Spot, bool bEntered);

	FDelegateHandle BrainHandle;
	FDelegateHandle NoiseHandle;
	FDelegateHandle ViewHandle;
	FDelegateHandle SpotHandle;
};
