#pragma once

#include "CoreMinimal.h"
#include "QuestObjective.h"
#include "QuestObjective_Wait.generated.h"

/**
 * "Hold on for N seconds": completes when its time runs out (the opposite of a time limit).
 * Survive until the doors open, keep the pump running, wait for the elevator. Uses the base time
 * limit (TimeLimitSeconds), so the countdown shows in the journal and resumes after a load.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Wait (complete after a delay)"))
class QUESTSYSTEM_API UQuestObjective_Wait : public UQuestObjective
{
	GENERATED_BODY()

public:
	UQuestObjective_Wait();

protected:
	virtual void OnTimeLimitExpired() override;
};
