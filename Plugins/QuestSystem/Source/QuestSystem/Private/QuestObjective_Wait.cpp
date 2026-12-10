#include "QuestObjective_Wait.h"

UQuestObjective_Wait::UQuestObjective_Wait()
{
	bHasTimeLimit = true;
	TimeLimitSeconds = 30.f;
}

void UQuestObjective_Wait::OnTimeLimitExpired()
{
	if (CurrentState == EQuestObjectiveState::Active)
	{
		ObjectiveComplete();
	}
}
