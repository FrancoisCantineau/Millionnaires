#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MissionShopBridge.generated.h"

/**
 * Pays the money of a succeeded mission (Event.Mission.Reward, Magnitude) into the inventory of the
 * player's pawn. What does not fit is kept and tried again (full pockets, pawn being replaced).
 */
UCLASS()
class MISSIONSHOPBRIDGE_API UMissionShopBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Money still to be paid. */
	UFUNCTION(BlueprintPure, Category = "Mission")
	int32 GetUnpaid() const { return Unpaid; }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void PayNow();

	FDelegateHandle RewardHandle;
	FTimerHandle RetryTimer;
	int32 Unpaid = 0;
};
