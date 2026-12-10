#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewRescueIntercomBridge.generated.h"

struct FEventContext;
class URecruitableCrewComponent;

/**
 * PROJECT GLUE between CrewRescue and Intercom.
 *  - Event.Crew.Distress: the lost crewmate calls the control room from the nearest intercom box
 *    (opening = its distress line, answers = the UIntercomCallerProfile with its CrewId); not
 *    again for a few minutes after the player talked to it (it waits for help).
 *  - Event.Intercom.Call.Missed (a real call): URecruitableCrewComponent::RegisterUnansweredCall.
 *  - Event.Intercom.Call.Answered: ResetUnansweredCalls.
 *  - Event.Crew.Found / Recruited / Taken: its calls stop.
 * Disable this plugin and lost crewmates only shout through doors and speakers.
 */
UCLASS()
class CREWRESCUEINTERCOMBRIDGE_API UCrewRescueIntercomBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleDistress(const FEventContext& Context);
	void HandleCallOutcome(const FEventContext& Context, bool bAnswered);
	void HandleCrewGone(const FEventContext& Context);

	TArray<TPair<FGameplayTag, FDelegateHandle>> Handles;

	/** CrewId -> world time of the last answered call. */
	TMap<FName, double> LastAnswered;
};
