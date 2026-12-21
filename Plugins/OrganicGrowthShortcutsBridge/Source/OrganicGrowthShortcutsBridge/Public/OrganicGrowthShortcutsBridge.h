#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "OrganicGrowthShortcutsBridge.generated.h"

struct FEventContext;

/**
 * PROJECT GLUE between OrganicGrowth and ShipShortcuts: when the growth eats a breach open
 * (Event.Growth.BreachOpened), every link tag of the breach under "Shortcut" is unlocked
 * (UShortcutSubsystem::UnlockShortcut): saved, shown on the map, read by quests and placed
 * shortcut components. Disable this plugin and breaches only open their own panel.
 */
UCLASS()
class ORGANICGROWTHSHORTCUTSBRIDGE_API UOrganicGrowthShortcutsBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void HandleBreachOpened(const FEventContext& Context);

	FDelegateHandle BreachHandle;
};
