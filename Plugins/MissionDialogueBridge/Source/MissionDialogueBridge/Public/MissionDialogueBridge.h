#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MissionDialogueBridge.generated.h"

class UMissionDefinition;
struct FMissionCue;

/** Says the subtitles of the mission cues on the radio (UCommsSubsystem), with the name of who talks. */
UCLASS()
class MISSIONDIALOGUEBRIDGE_API UMissionDialogueBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleMissionCue(UMissionDefinition* Mission, const FMissionCue& Cue);
};
