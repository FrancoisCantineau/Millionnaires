#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MissionRunSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "ShortcutsMissionBridge.generated.h"

class UMissionDefinition;
class UShortcutSubsystem;

/**
 * PROJECT GLUE between ShipShortcuts and ShipMission: each mission of the dashboard with a Linked Zone
 * says how far it is, in plain words, with the shortcuts open now; and which shut one, among those the
 * player knows, would help. No minutes, no shortcut the player has not spotted.
 */
UCLASS()
class SHORTCUTSMISSIONBRIDGE_API UShortcutsMissionBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void Refresh();

	UFUNCTION()
	void HandleMissionStateChanged(UMissionDefinition* Mission, EMissionRunState NewState);

	/** What the way to this zone is like now, seen from the home zone. bHowFar: say the distance too. */
	TArray<FText> DescribeWay(const UShortcutSubsystem& Shortcuts, FGameplayTag Zone, bool bHowFar) const;

	TWeakObjectPtr<UShortcutSubsystem> BoundShortcuts;
	/** The missions that carry our note. */
	TArray<TWeakObjectPtr<UMissionDefinition>> Noted;
};
