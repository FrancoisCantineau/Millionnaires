#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "OrganicGrowthTypes.h"
#include "OrganicGrowthDeckMapBridge.generated.h"

class UOrganicGrowthSubsystem;

/**
 * PROJECT GLUE between OrganicGrowth and DeckMap: every infested area gets a zone state (source
 * "Growth"): tinted by its level (Danger01), with a note naming its stage and its living hearts.
 * Texts: OrganicGrowthDeckMap.Stage.* and OrganicGrowthDeckMap.Hearts (Project Settings > Game Texts).
 * Disable this plugin and the map does not show the growth.
 */
UCLASS()
class ORGANICGROWTHDECKMAPBRIDGE_API UOrganicGrowthDeckMapBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Pushes every area's state to the map again. */
	void Refresh();

	static FText GetStageText(EGrowthStage Stage);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleGrowthChanged();

	UFUNCTION()
	void HandleHeartChanged(FName HeartId, bool bAlive);

	TWeakObjectPtr<UOrganicGrowthSubsystem> Growth;
	TSet<FGameplayTag> ShownAreas;
	/** Last pushed level per area: small moves are not worth a redraw. */
	TMap<FGameplayTag, float> ShownLevels;
};
