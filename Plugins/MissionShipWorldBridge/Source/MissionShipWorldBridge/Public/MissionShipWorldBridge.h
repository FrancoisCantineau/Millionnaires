#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "MissionDefinition.h"
#include "MissionShipWorldBridge.generated.h"

/**
 * PROJECT GLUE between ShipMission and ShipWorld. Listens to the mission cues and:
 * - Voice: plays it once on the speakers of SpeakerZone (every speaker if empty), through
 *   UMusicBroadcastSubsystem::PlayOneShot (music is ducked meanwhile).
 * - PowerCutZone: triggers an Incident.Power on that zone (lights to emergency, speakers off,
 *   metro held) through UIncidentManager.
 * - PowerRestoreZone: resolves the power incidents of that zone.
 * Disable this plugin and missions still run, silently.
 */
UCLASS()
class MISSIONSHIPWORLDBRIDGE_API UMissionShipWorldBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Power cut / restore by hand (Blueprint, debug), same as a cue would do. */
	UFUNCTION(BlueprintCallable, Category = "Mission|Ship")
	void CutPowerInZone(FGameplayTag Zone);

	UFUNCTION(BlueprintCallable, Category = "Mission|Ship")
	void RestorePowerInZone(FGameplayTag Zone);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleMissionCue(UMissionDefinition* Mission, const FMissionCue& Cue);

	class UGameInstance* GetGameInstance() const;
};
