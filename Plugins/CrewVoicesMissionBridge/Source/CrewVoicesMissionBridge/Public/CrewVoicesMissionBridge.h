#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewVoicesMissionBridge.generated.h"

class UMissionDefinition;
enum class EMissionRunState : uint8;
struct FMissionCue;

/**
 * Missions and the crew that follows them on the radio:
 *  - the player is home or away (the control room volume of the missions), the topic is the running mission;
 *  - a cue written for a crew member who cannot talk now (out, asleep, lost, or played by the player) is
 *    said by the calmest one there, else by the ship's computer;
 *  - from the second time a mission is played, or once somebody else than the starting character plays it,
 *    the crew's cues are replaced by other lines of the book when it has some.
 */
UCLASS()
class CREWVOICESMISSIONBRIDGE_API UCrewVoicesMissionBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void EditCue(const UMissionDefinition* Mission, FMissionCue& Cue);
	void UpdatePlayer();

	bool bHomeSeen = false;
	FTimerHandle UpdateTimer;
	FDelegateHandle EditHandle;
};
