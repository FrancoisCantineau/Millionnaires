#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "RepairPointsShortcutsBridge.generated.h"

class URepairPointComponent;
class UShortcutSubsystem;

/**
 * PROJECT GLUE between RepairPoints and ShipShortcuts, for the points whose Repair Tag is a shortcut
 * (Shortcut.*): to repair while that shortcut is shut; repaired (all of them, if several points of the
 * level have the tag), it opens. The way to give an elevator its power back.
 */
UCLASS()
class REPAIRPOINTSSHORTCUTSBRIDGE_API URepairPointsShortcutsBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleShortcutUnlocked(FGameplayTag ShortcutTag);

	UFUNCTION()
	void RefreshAll();

	void HandlePointRegistered(URepairPointComponent* Point);
	void HandlePointRepaired(URepairPointComponent* Point, AActor* Worker);
	void HandleRepairStarted(const struct FEventContext& Context);

	void RefreshPoint(URepairPointComponent* Point) const;

	TWeakObjectPtr<UShortcutSubsystem> BoundShortcuts;
	FDelegateHandle RegisteredHandle;
	FDelegateHandle RepairedHandle;
	FDelegateHandle StartedHandle;
};
