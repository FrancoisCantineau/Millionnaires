#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "PlayerRecoverySettings.generated.h"

class APawn;

/** A crew member that can take over, used when no roster provider (Dispatch) is registered. */
USTRUCT(BlueprintType)
struct PLAYERRECOVERY_API FCrewRelayFallbackMember
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crew")
	FName CrewId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crew")
	FText DisplayName;

	/** Empty = same pawn class as the one that went down. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crew")
	TSoftClassPtr<APawn> PawnClass;
};

/** Project Settings > Game > Player Recovery. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Player Recovery"))
class PLAYERRECOVERY_API UPlayerRecoverySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPlayerRecoverySettings();

	/** When the player goes down, take over another crew member instead of waking up at the infirmary. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew Relay")
	bool bCrewRelayEnabled = true;

	/** Relay only between a RelayStartEvents and a RelayEndEvents (during a mission). Off = always. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew Relay", meta = (EditCondition = "bCrewRelayEnabled"))
	bool bRelayOnlyWhenAllowed = true;

	/** Event bus tags that allow the relay (Event.Mission.Started). */
	UPROPERTY(Config, EditAnywhere, Category = "Crew Relay", meta = (EditCondition = "bCrewRelayEnabled"))
	FGameplayTagContainer RelayStartEvents;

	/** Event bus tags that end it (Event.Mission.Succeeded, Failed, Aborted). */
	UPROPERTY(Config, EditAnywhere, Category = "Crew Relay", meta = (EditCondition = "bCrewRelayEnabled"))
	FGameplayTagContainer RelayEndEvents;

	/**
	 * Crew id of the character the player starts the game with, when its pawn has no Crew Member
	 * component (or one without an id): its body can then be found, carried and saved like the others.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Crew Relay")
	FName StartingCrewId = TEXT("Player");

	/** Its name (empty = the id). */
	UPROPERTY(Config, EditAnywhere, Category = "Crew Relay")
	FText StartingCrewName;

	/** Crew used when no roster provider is registered (no Dispatch). */
	UPROPERTY(Config, EditAnywhere, Category = "Crew Relay", meta = (TitleProperty = "CrewId"))
	TArray<FCrewRelayFallbackMember> FallbackRoster;

	UPROPERTY(Config, EditAnywhere, Category = "Crew Relay", meta = (ClampMin = "0.0", Units = "s"))
	float RelayFadeOutTime = 2.5f;

	/** Black screen with the name of the next crew member. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew Relay", meta = (ClampMin = "0.0", Units = "s"))
	float RelayBlackScreenTime = 2.f;

	/** Time to choose who takes over, when something shows the choice (CrewRelayChoice). Then the best one goes. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew Relay", meta = (ClampMin = "1.0", Units = "s"))
	float RelayChoiceTime = 25.f;

	UPROPERTY(Config, EditAnywhere, Category = "Crew Relay", meta = (ClampMin = "0.0", Units = "s"))
	float RelayFadeInTime = 2.f;

	/** A carried body dropped this close to an accepting recovery point is saved. */
	UPROPERTY(Config, EditAnywhere, Category = "Bodies", meta = (ClampMin = "0.0", Units = "cm"))
	float RecoveryRadius = 300.f;

	/** Remove the body from the level once saved (the crew member is back in the roster). */
	UPROPERTY(Config, EditAnywhere, Category = "Bodies")
	bool bDestroyRecoveredBodies = true;
};
