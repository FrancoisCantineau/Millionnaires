#include "QuestObjective_Counter.h"
#include "QuestSystemLog.h"
#include "Event/GameplayEventBus.h"
#include "Core/GameplayEventContext.h"
#include "Engine/GameInstance.h"

UQuestObjective_Counter::UQuestObjective_Counter()
{
	CurrentCount = 0;
}

void UQuestObjective_Counter::Initialize(UObject* InOwner)
{
	Super::Initialize(InOwner);
	CurrentCount = 0;
}

void UQuestObjective_Counter::ObjectiveActivate()
{
	Super::ObjectiveActivate();

	if (UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UGameplayEventBus* Bus = GameInstance->GetSubsystem<UGameplayEventBus>())
		{
			BusSubscriptionHandle = Bus->SubscribeNative(ListenEventTag, this, [this](const FEventContext& Context)
			{
				HandleEvent(Context);
			}, bIncludeChildTags);
		}
	}
}

void UQuestObjective_Counter::HandleEvent(const FEventContext& Context)
{
	if (CurrentState != EQuestObjectiveState::Active)
	{
		return;
	}
	if (!RequiredEventTags.IsEmpty() && !Context.AdditionalTags.HasAll(RequiredEventTags))
	{
		return;
	}
	if (!RequiredEventName.IsNone() && Context.Name != RequiredEventName)
	{
		return;
	}

	CurrentCount = FMath::Min(CurrentCount + 1, TargetCount);

	UE_LOG(LogQuest, Log, TEXT("QuestObjective_Counter: %d / %d (tag: %s)"), CurrentCount, TargetCount, *ListenEventTag.ToString());

	if (CurrentCount >= TargetCount)
	{
		ObjectiveComplete();
	}
	else
	{
		NotifyProgressChanged();
	}
}

void UQuestObjective_Counter::UnsubscribeFromBus()
{
	if (UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UGameplayEventBus* Bus = GameInstance->GetSubsystem<UGameplayEventBus>())
		{
			Bus->Unsubscribe(ListenEventTag, BusSubscriptionHandle);
		}
	}
	BusSubscriptionHandle.Reset();
}

void UQuestObjective_Counter::ObjectiveComplete()
{
	UnsubscribeFromBus();
	Super::ObjectiveComplete();
}

void UQuestObjective_Counter::ObjectiveFail()
{
	UnsubscribeFromBus();
	Super::ObjectiveFail();
}

void UQuestObjective_Counter::ObjectiveAbort()
{
	UnsubscribeFromBus();
	Super::ObjectiveAbort();
}
