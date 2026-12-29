#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "Core/WorldSaveable.h"
#include "StructUtils/InstancedStruct.h"
#include "Subsystems/WorldSubsystem.h"
#include "MissionShopBridge.generated.h"

USTRUCT()
struct MISSIONSHOPBRIDGE_API FMissionPaySaveData
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Unpaid = 0;
};

/**
 * Pays the money of a succeeded mission (Event.Mission.Reward, Magnitude) into the inventory of the
 * player's pawn. What does not fit is kept and tried again (full pockets, pawn being replaced),
 * even after a load (record "MissionPay").
 */
UCLASS()
class MISSIONSHOPBRIDGE_API UMissionShopBridge : public UWorldSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

	/** Money still to be paid. */
	UFUNCTION(BlueprintPure, Category = "Mission")
	int32 GetUnpaid() const { return Unpaid; }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void PayNow();

	FDelegateHandle RewardHandle;
	FTimerHandle RetryTimer;
	FWorldSaveable SaveEntry;
	int32 Unpaid = 0;
};
