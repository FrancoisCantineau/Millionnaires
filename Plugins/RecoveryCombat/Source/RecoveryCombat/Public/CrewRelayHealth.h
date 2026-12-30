#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewRelayHealth.generated.h"

/**
 * A hurt crew member takes over hurt: after a relay, the new pawn's health follows the roster's
 * (never under MinHealth01: taking over someone dying is no second chance).
 */
UCLASS()
class RECOVERYCOMBAT_API UCrewRelayHealth : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew Relay", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float MinHealth01 = 0.4f;

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	UFUNCTION()
	void HandleRelay(FName DownCrewId, FName NewCrewId);

	void ApplyHealth(FName CrewId);
};
