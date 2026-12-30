#include "QuestComponent.h"
#include "QuestSystemLog.h"
#include "QuestDefinition.h"
#include "QuestSystemTags.h"
#include "GameFramework/Pawn.h"
#include "Event/GameplayEventBus.h"
#include "Core/GameplayEventContext.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/PlayerState.h"
#include "Engine/GameInstance.h"

UQuestComponent::UQuestComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
}

void UQuestComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UQuestComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		if (UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
		{
			if (UGameplayEventBus* Bus = GameInstance->GetSubsystem<UGameplayEventBus>())
			{
				for (const TPair<FGameplayTag, FDelegateHandle>& Pair : BusSubscriptions)
				{
					Bus->Unsubscribe(Pair.Key, Pair.Value);
				}
			}
		}
	}
	BusSubscriptions.Empty();

	Super::EndPlay(EndPlayReason);
}

void UQuestComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UQuestComponent, ActiveQuestStates);
}

void UQuestComponent::RegisterQuestDefinition(UQuestDefinition* Definition)
{
	// Definitions themselves are just local content (packaged DataAssets) - registering them
	// only matters for server-side bus subscriptions and quest-start lookups, so both server
	// and clients call this locally; only the resulting ActiveQuestStates snapshot replicates.
	if (!Definition || Definition->QuestId.IsNone())
	{
		UE_LOG(LogQuest, Warning, TEXT("UQuestComponent::RegisterQuestDefinition - invalid definition or missing QuestId"));
		return;
	}

	AvailableQuests.Add(Definition->QuestId, Definition);

	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	if (Definition->StartEventTag.IsValid())
	{
		if (UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
		{
			if (UGameplayEventBus* Bus = GameInstance->GetSubsystem<UGameplayEventBus>())
			{
				FName QuestId = Definition->QuestId;
				FDelegateHandle Handle = Bus->SubscribeNative(Definition->StartEventTag, this, [this, QuestId](const FEventContext&)
				{
					StartQuestById(QuestId);
				});
				BusSubscriptions.Add(Definition->StartEventTag, Handle);
			}
		}
	}
}

bool UQuestComponent::StartQuestById(FName QuestId)
{
	if (TObjectPtr<UQuestDefinition>* Found = AvailableQuests.Find(QuestId))
	{
		return StartQuest(*Found);
	}

	UE_LOG(LogQuest, Warning, TEXT("UQuestComponent::StartQuestById - '%s' was never registered via RegisterQuestDefinition"), *QuestId.ToString());
	return false;
}

bool UQuestComponent::StartQuest(UQuestDefinition* Definition)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		UE_LOG(LogQuest, Warning, TEXT("UQuestComponent::StartQuest - called on a client, ignored. Route this through a server RPC in gameplay code."));
		return false;
	}

	if (!Definition)
	{
		return false;
	}

	for (const FQuestRuntimeState& Existing : ActiveQuestStates)
	{
		if (Existing.QuestId == Definition->QuestId)
		{
			UE_LOG(LogQuest, Warning, TEXT("UQuestComponent::StartQuest - '%s' is already started"), *Definition->QuestId.ToString());
			return false;
		}
	}

	for (const FName& Required : Definition->RequiredCompletedQuests)
	{
		if (!IsQuestCompleted(Required))
		{
			UE_LOG(LogQuest, Log, TEXT("UQuestComponent::StartQuest - '%s' waits for '%s' to be completed"), *Definition->QuestId.ToString(), *Required.ToString());
			return false;
		}
	}

	FQuestRuntimeState NewState;
	NewState.QuestId = Definition->QuestId;
	NewState.State = EQuestState::Active;

	for (const FQuestObjectiveEntry& Entry : Definition->Objectives)
	{
		FQuestObjectiveRuntimeState ObjState;
		ObjState.ObjectiveId = Entry.ObjectiveId;
		ObjState.State = EQuestObjectiveState::Inactive;
		NewState.Objectives.Add(ObjState);
	}

	int32 Index = ActiveQuestStates.Add(NewState);
	ActivateEligibleObjectives(ActiveQuestStates[Index]);

	const FName QuestId = Definition->QuestId;
	OnQuestStateChanged.Broadcast(QuestId);
	PublishQuestEvent(TAG_Event_Quest_Started, QuestId);
	return true;
}

bool UQuestComponent::CanStartQuest(FName QuestId) const
{
	const UQuestDefinition* Definition = GetQuestDefinition(QuestId);
	if (!Definition)
	{
		return false;
	}
	if (ActiveQuestStates.ContainsByPredicate([&QuestId](const FQuestRuntimeState& Q) { return Q.QuestId == QuestId; }))
	{
		return false;
	}
	for (const FName& Required : Definition->RequiredCompletedQuests)
	{
		if (!IsQuestCompleted(Required))
		{
			return false;
		}
	}
	return true;
}

bool UQuestComponent::IsQuestCompleted(FName QuestId) const
{
	const FQuestRuntimeState* Found = ActiveQuestStates.FindByPredicate([&QuestId](const FQuestRuntimeState& Q) { return Q.QuestId == QuestId; });
	return Found && Found->State == EQuestState::Completed;
}

void UQuestComponent::FinishQuest(FQuestRuntimeState& QuestState, bool bSuccess)
{
	const FName QuestId = QuestState.QuestId;

	// Live objectives of this quest stop listening (forced end, or another objective failed).
	TArray<UQuestObjective*> ToAbort;
	for (const TPair<TObjectPtr<UQuestObjective>, TPair<FName, FName>>& Pair : ServerOnlyLiveInstances)
	{
		if (Pair.Value.Key == QuestId && Pair.Key)
		{
			ToAbort.Add(Pair.Key);
		}
	}
	for (UQuestObjective* Objective : ToAbort)
	{
		ServerOnlyLiveInstances.Remove(Objective);
		LiveObjectiveRefs.Remove(Objective);
		Objective->ObjectiveAbort();
	}

	// Every still-open objective follows the quest, so a UI never shows stale "in progress" entries.
	for (FQuestObjectiveRuntimeState& ObjState : QuestState.Objectives)
	{
		if (ObjState.State == EQuestObjectiveState::Active || ObjState.State == EQuestObjectiveState::Inactive)
		{
			ObjState.State = bSuccess ? EQuestObjectiveState::Completed : EQuestObjectiveState::Failed;
		}
	}
	QuestState.State = bSuccess ? EQuestState::Completed : EQuestState::Failed;
	UE_LOG(LogQuest, Log, TEXT("Quest '%s' %s"), *QuestId.ToString(), bSuccess ? TEXT("completed") : TEXT("failed"));
}

void UQuestComponent::PublishQuestEvent(const FGameplayTag& EventTag, FName QuestId, FName ObjectiveId) const
{
	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	if (!Bus || !EventTag.IsValid())
	{
		return;
	}
	const UQuestDefinition* Definition = GetQuestDefinition(QuestId);

	// The component usually sits on the PlayerState: send the pawn when there is one.
	AActor* Sender = GetOwner();
	if (const APlayerState* PlayerState = Cast<APlayerState>(GetOwner()))
	{
		if (APawn* Pawn = PlayerState->GetPawn())
		{
			Sender = Pawn;
		}
	}
	FEventContext Context = FEventContext::Make(EventTag, Sender, Sender);
	if (Definition)
	{
		Context.AdditionalTags = Definition->QuestTags;
		Context.Payload = const_cast<UQuestDefinition*>(Definition);
	}
	Context.Name = ObjectiveId.IsNone() ? QuestId : ObjectiveId;
	Bus->Broadcast(EventTag, Context);
}

void UQuestComponent::PublishQuestEnd(FName QuestId, bool bSuccess) const
{
	PublishQuestEvent(bSuccess ? FGameplayTag(TAG_Event_Quest_Completed) : FGameplayTag(TAG_Event_Quest_Failed), QuestId);

	const UQuestDefinition* Definition = GetQuestDefinition(QuestId);
	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	if (!Definition || !Bus)
	{
		return;
	}
	for (const FQuestEventToPublish& Event : bSuccess ? Definition->OnCompletedEvents : Definition->OnFailedEvents)
	{
		if (Event.EventTag.IsValid())
		{
			Bus->PublishEventWithDetails(Event.EventTag, GetOwner(), Event.AdditionalTags, Event.Magnitude, QuestId);
		}
	}
}

bool UQuestComponent::FailQuestById(FName QuestId)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		UE_LOG(LogQuest, Warning, TEXT("UQuestComponent::FailQuestById - called on a client, ignored. Route this through a server RPC in gameplay code."));
		return false;
	}

	FQuestRuntimeState* QuestState = ActiveQuestStates.FindByPredicate(
		[&QuestId](const FQuestRuntimeState& Q) { return Q.QuestId == QuestId; });

	if (!QuestState || QuestState->State != EQuestState::Active)
	{
		return false;
	}

	FinishQuest(*QuestState, false);

	OnQuestStateChanged.Broadcast(QuestId);
	PublishQuestEnd(QuestId, false);
	return true;
}

bool UQuestComponent::CompleteQuestById(FName QuestId)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		UE_LOG(LogQuest, Warning, TEXT("UQuestComponent::CompleteQuestById - called on a client, ignored. Route this through a server RPC in gameplay code."));
		return false;
	}

	FQuestRuntimeState* QuestState = ActiveQuestStates.FindByPredicate(
		[&QuestId](const FQuestRuntimeState& Q) { return Q.QuestId == QuestId; });

	if (!QuestState || QuestState->State != EQuestState::Active)
	{
		return false;
	}

	// Bypasses each objective's own condition on purpose: a scripted resolution.
	FinishQuest(*QuestState, true);

	OnQuestStateChanged.Broadcast(QuestId);
	PublishQuestEnd(QuestId, true);
	return true;
}

void UQuestComponent::ActivateEligibleObjectives(FQuestRuntimeState& QuestState)
{
	TObjectPtr<UQuestDefinition>* DefinitionPtr = AvailableQuests.Find(QuestState.QuestId);
	if (!DefinitionPtr || !*DefinitionPtr)
	{
		return;
	}
	UQuestDefinition* Definition = *DefinitionPtr;

	for (FQuestObjectiveRuntimeState& ObjState : QuestState.Objectives)
	{
		if (ObjState.State != EQuestObjectiveState::Inactive)
		{
			continue;
		}

		const FQuestObjectiveEntry* Entry = Definition->Objectives.FindByPredicate(
			[&ObjState](const FQuestObjectiveEntry& E) { return E.ObjectiveId == ObjState.ObjectiveId; });
		if (!Entry || !Entry->ObjectiveTemplate)
		{
			continue;
		}

		bool bDependenciesMet = true;
		for (const FName& DepId : Entry->Dependencies)
		{
			const FQuestObjectiveRuntimeState* DepState = QuestState.Objectives.FindByPredicate(
				[&DepId](const FQuestObjectiveRuntimeState& O) { return O.ObjectiveId == DepId; });
			if (!DepState || DepState->State != EQuestObjectiveState::Completed)
			{
				bDependenciesMet = false;
				break;
			}
		}

		if (!bDependenciesMet)
		{
			continue;
		}

		UQuestObjective* Instance = DuplicateObject<UQuestObjective>(Entry->ObjectiveTemplate, this);
		Instance->Initialize(this);
		Instance->ObjectiveActivate();

		ServerOnlyLiveInstances.Add(Instance, TPair<FName, FName>(QuestState.QuestId, ObjState.ObjectiveId));
		LiveObjectiveRefs.Add(Instance);

		ObjState.State = EQuestObjectiveState::Active;
		ObjState.ProgressCurrent = Instance->GetProgressCurrent();
		ObjState.ProgressTarget = Instance->GetProgressTarget();
		ObjState.DisplayFields = Instance->GetDisplayFields();
		ObjState.ActivationServerTime = Instance->HasTimeLimit() && GetWorld() ? GetWorld()->GetTimeSeconds() : -1.0f;
	}
}

bool UQuestComponent::FindOwningEntry(UQuestObjective* Objective, FName& OutQuestId, FName& OutObjectiveId)
{
	if (const TPair<FName, FName>* Found = ServerOnlyLiveInstances.Find(Objective))
	{
		OutQuestId = Found->Key;
		OutObjectiveId = Found->Value;
		return true;
	}
	return false;
}

void UQuestComponent::OnObjectiveCompleted(UQuestObjective* Objective)
{
	FName QuestId, ObjectiveId;
	if (!FindOwningEntry(Objective, QuestId, ObjectiveId))
	{
		return;
	}
	ServerOnlyLiveInstances.Remove(Objective);
	LiveObjectiveRefs.Remove(Objective);

	FQuestRuntimeState* QuestState = ActiveQuestStates.FindByPredicate(
		[&QuestId](const FQuestRuntimeState& Q) { return Q.QuestId == QuestId; });
	if (!QuestState)
	{
		return;
	}

	FQuestObjectiveRuntimeState* ObjState = QuestState->Objectives.FindByPredicate(
		[&ObjectiveId](const FQuestObjectiveRuntimeState& O) { return O.ObjectiveId == ObjectiveId; });
	if (ObjState)
	{
		ObjState->State = EQuestObjectiveState::Completed;
		ObjState->ProgressCurrent = Objective->GetProgressCurrent();
		ObjState->ProgressTarget = Objective->GetProgressTarget();
		ObjState->DisplayFields = Objective->GetDisplayFields();
	}

	ActivateEligibleObjectives(*QuestState);
	const bool bQuestDone = CheckQuestCompletion(*QuestState);

	// Publish last: a listener may start another quest (and reallocate ActiveQuestStates).
	OnQuestStateChanged.Broadcast(QuestId);
	PublishQuestEvent(TAG_Event_Quest_ObjectiveCompleted, QuestId, ObjectiveId);
	if (bQuestDone)
	{
		PublishQuestEnd(QuestId, true);
	}
}

void UQuestComponent::OnObjectiveProgressChanged(UQuestObjective* Objective)
{
	FName QuestId, ObjectiveId;
	if (!FindOwningEntry(Objective, QuestId, ObjectiveId))
	{
		return;
	}

	FQuestRuntimeState* QuestState = ActiveQuestStates.FindByPredicate(
		[&QuestId](const FQuestRuntimeState& Q) { return Q.QuestId == QuestId; });
	if (!QuestState)
	{
		return;
	}

	FQuestObjectiveRuntimeState* ObjState = QuestState->Objectives.FindByPredicate(
		[&ObjectiveId](const FQuestObjectiveRuntimeState& O) { return O.ObjectiveId == ObjectiveId; });
	if (ObjState)
	{
		// Deliberately only the display-facing snapshot - never State, Dependencies, or
		// completion logic. Those only ever change via OnObjectiveCompleted/OnObjectiveFailed.
		ObjState->ProgressCurrent = Objective->GetProgressCurrent();
		ObjState->ProgressTarget = Objective->GetProgressTarget();
		ObjState->DisplayFields = Objective->GetDisplayFields();
	}

	OnQuestStateChanged.Broadcast(QuestId);
}

void UQuestComponent::OnObjectiveFailed(UQuestObjective* Objective)
{
	FName QuestId, ObjectiveId;
	if (!FindOwningEntry(Objective, QuestId, ObjectiveId))
	{
		return;
	}
	ServerOnlyLiveInstances.Remove(Objective);
	LiveObjectiveRefs.Remove(Objective);

	FQuestRuntimeState* QuestState = ActiveQuestStates.FindByPredicate(
		[&QuestId](const FQuestRuntimeState& Q) { return Q.QuestId == QuestId; });
	if (!QuestState)
	{
		return;
	}

	FQuestObjectiveRuntimeState* ObjState = QuestState->Objectives.FindByPredicate(
		[&ObjectiveId](const FQuestObjectiveRuntimeState& O) { return O.ObjectiveId == ObjectiveId; });
	if (ObjState)
	{
		ObjState->State = EQuestObjectiveState::Failed;
	}

	// Any failed objective fails the whole quest (the others stop listening).
	FinishQuest(*QuestState, false);

	OnQuestStateChanged.Broadcast(QuestId);
	PublishQuestEnd(QuestId, false);
}

bool UQuestComponent::CheckQuestCompletion(FQuestRuntimeState& QuestState)
{
	if (QuestState.State != EQuestState::Active)
	{
		return false;
	}
	for (const FQuestObjectiveRuntimeState& ObjState : QuestState.Objectives)
	{
		if (ObjState.State != EQuestObjectiveState::Completed)
		{
			return false;
		}
	}
	FinishQuest(QuestState, true);
	return true;
}

bool UQuestComponent::GetQuestState(FName QuestId, FQuestRuntimeState& OutState) const
{
	if (const FQuestRuntimeState* Found = ActiveQuestStates.FindByPredicate(
		[&QuestId](const FQuestRuntimeState& Q) { return Q.QuestId == QuestId; }))
	{
		OutState = *Found;
		return true;
	}
	return false;
}

UQuestDefinition* UQuestComponent::GetQuestDefinition(FName QuestId) const
{
	if (const TObjectPtr<UQuestDefinition>* Found = AvailableQuests.Find(QuestId))
	{
		return *Found;
	}
	return nullptr;
}

FQuestSaveData UQuestComponent::CaptureSaveData() const
{
	FQuestSaveData SaveData;
	SaveData.Quests = ActiveQuestStates;

	// Time limits resume where they were.
	for (const TPair<TObjectPtr<UQuestObjective>, TPair<FName, FName>>& Pair : ServerOnlyLiveInstances)
	{
		const UQuestObjective* Objective = Pair.Key;
		if (!Objective || !Objective->HasTimeLimit())
		{
			continue;
		}
		FQuestRuntimeState* QuestState = SaveData.Quests.FindByPredicate([&Pair](const FQuestRuntimeState& Q) { return Q.QuestId == Pair.Value.Key; });
		FQuestObjectiveRuntimeState* ObjState = QuestState ? QuestState->Objectives.FindByPredicate(
			[&Pair](const FQuestObjectiveRuntimeState& O) { return O.ObjectiveId == Pair.Value.Value; }) : nullptr;
		if (ObjState)
		{
			ObjState->SavedRemainingTime = Objective->GetRemainingTime();
		}
	}
	return SaveData;
}

void UQuestComponent::RestoreSaveData(const FQuestSaveData& SaveData)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		UE_LOG(LogQuest, Warning, TEXT("UQuestComponent::RestoreSaveData - called on a client, ignored."));
		return;
	}

	// Discard any live instances from before the load (there shouldn't normally be any at this
	// point, e.g. right after level load, but this keeps restore safe to call more than once).
	ServerOnlyLiveInstances.Empty();
	LiveObjectiveRefs.Empty();

	ActiveQuestStates = SaveData.Quests;

	for (FQuestRuntimeState& QuestState : ActiveQuestStates)
	{
		if (QuestState.State != EQuestState::Active)
		{
			continue;
		}

		UQuestDefinition* Definition = GetQuestDefinition(QuestState.QuestId);
		if (!Definition)
		{
			UE_LOG(LogQuest, Warning, TEXT("UQuestComponent::RestoreSaveData - '%s' has no registered definition, its objectives won't resume. Call RegisterQuestDefinition before RestoreSaveData."), *QuestState.QuestId.ToString());
			continue;
		}

		for (FQuestObjectiveRuntimeState& ObjState : QuestState.Objectives)
		{
			if (ObjState.State != EQuestObjectiveState::Active)
			{
				continue;
			}

			const FQuestObjectiveEntry* Entry = Definition->Objectives.FindByPredicate(
				[&ObjState](const FQuestObjectiveEntry& E) { return E.ObjectiveId == ObjState.ObjectiveId; });
			if (!Entry || !Entry->ObjectiveTemplate)
			{
				continue;
			}

			// Recreate the live instance, fast-forward its progress and resume its time limit.
			UQuestObjective* Instance = DuplicateObject<UQuestObjective>(Entry->ObjectiveTemplate, this);
			Instance->Initialize(this);
			Instance->ObjectiveActivate();
			Instance->SetProgressCurrent(ObjState.ProgressCurrent);
			if (Instance->HasTimeLimit() && ObjState.SavedRemainingTime > 0.f)
			{
				Instance->SetRemainingTime(ObjState.SavedRemainingTime);
				if (const UWorld* World = GetWorld())
				{
					// Clients compute the countdown from ActivationServerTime + TimeLimitSeconds.
					ObjState.ActivationServerTime = World->GetTimeSeconds() - (Instance->GetTimeLimitSeconds() - ObjState.SavedRemainingTime);
				}
			}
			else if (Instance->HasTimeLimit() && GetWorld())
			{
				ObjState.ActivationServerTime = GetWorld()->GetTimeSeconds();
			}
			ObjState.SavedRemainingTime = -1.f;

			ServerOnlyLiveInstances.Add(Instance, TPair<FName, FName>(QuestState.QuestId, ObjState.ObjectiveId));
			LiveObjectiveRefs.Add(Instance);
		}
	}

	OnQuestStateChanged.Broadcast(NAME_None);
}

void UQuestComponent::OnRep_ActiveQuestStates()
{
	// Fires on clients whenever the whole array changes. We don't know which specific quest
	// changed from this alone (no per-element RepNotify without a FastArraySerializer), so
	// broadcast a wildcard-ish refresh: UI bound to this should just re-pull GetActiveQuestStates().
	// Known limitation, not built: a proper FFastArraySerializer would give per-quest deltas
	// and be cheaper on the wire - worth it once there are many simultaneous quests.
	for (const FQuestRuntimeState& QuestState : ActiveQuestStates)
	{
		OnQuestStateChanged.Broadcast(QuestState.QuestId);
	}
}
