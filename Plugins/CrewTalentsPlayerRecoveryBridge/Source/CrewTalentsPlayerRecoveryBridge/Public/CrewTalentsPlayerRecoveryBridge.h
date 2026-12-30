#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewTalentsPlayerRecoveryBridge.generated.h"

class ARecoveryPoint;

/**
 * PROJECT GLUE between CrewTalents and PlayerRecovery: who the player is, how fast they carry a body, and what
 * a rescue leaves behind (an injury for the one saved, a bond with the one who came).
 * Disable this plugin: the player has no talent, whoever they are.
 */
UCLASS()
class CREWTALENTSPLAYERRECOVERYBRIDGE_API UCrewTalentsPlayerRecoveryBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleBodyRecovered(FName CrewId, const FText& DisplayName, ARecoveryPoint* Point);

	void Refresh();

	/** Bond between the saved and the saver. */
	float RescueBond = 0.3f;
	FTimerHandle RefreshTimer;
};
