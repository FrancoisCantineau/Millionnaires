#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DispatchPlayerRecoverySettings.generated.h"

class UDispatchAgentProfile;

/** Project Settings > Game > Dispatch Player Recovery. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Dispatch Player Recovery"))
class DISPATCHPLAYERRECOVERY_API UDispatchPlayerRecoverySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDispatchPlayerRecoverySettings();

	/**
	 * Profile of the character the player starts with. Its AgentId is the Starting Crew Id of the
	 * Player Recovery settings. The Dispatch learns about them the day they fall: missing, then, once
	 * brought back to the infirmary, a crew member like the others. Empty = the Dispatch never knows.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Crew")
	TSoftObjectPtr<UDispatchAgentProfile> PlayerProfile;

	/** Health of a crew member whose body was brought back (they stay in the infirmary until healed). */
	UPROPERTY(Config, EditAnywhere, Category = "Crew", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float RecoveredHealth01 = 0.2f;
};
