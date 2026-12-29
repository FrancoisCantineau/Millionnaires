#include "SurvivorsSabotageBridge.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"
#include "Event/GameplayEventBus.h"
#include "SabotageCase.h"
#include "SabotageSubsystem.h"
#include "SabotageTags.h"
#include "SurvivorComponent.h"
#include "SurvivorsSubsystem.h"
#include "SurvivorsTags.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "SurvivorsSabotageBridge"

// ---------------------------------------------------------------------------------------------
// Testimony reward
// ---------------------------------------------------------------------------------------------

void USurvivorReward_SabotageTestimony::Grant_Implementation(USurvivorComponent* Survivor, AActor* Player)
{
	USabotageSubsystem* Sabotage = USabotageSubsystem::Get(Survivor);
	const USabotageCase* Case = Sabotage ? Sabotage->GetCase() : nullptr;
	if (!Survivor || !Case)
	{
		return;
	}
	FSabotageTestimony Testimony;
	if (!Sabotage->RequestTestimony(Survivor->SurvivorId, bLie, Testimony))
	{
		return;
	}
	FSurvivorLine Line;
	Line.Subtitle = FText::Format(GameText::Get(TEXT("SurvivorsSabotage.Testimony"),
		LOCTEXT("Testimony", "One thing I am sure of: the one you are looking for {0}.")), Case->GetTraitLabel(Testimony.ClaimedTrait));
	Survivor->Speak(Line, nullptr);
}

// ---------------------------------------------------------------------------------------------
// Bridge
// ---------------------------------------------------------------------------------------------

void USurvivorsSabotageBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	USurvivorsSubsystem* Survivors = Collection.InitializeDependency<USurvivorsSubsystem>();
	Collection.InitializeDependency<USabotageSubsystem>();
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);

	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("SurvivorsSabotage"), this);
	}

	if (Survivors)
	{
		RegisteredHandle = Survivors->OnSurvivorRegistered.AddUObject(this, &USurvivorsSabotageBridge::HandleSurvivorRegistered);
	}
	if (!Bus)
	{
		return;
	}
	auto Listen = [this, Bus](const FGameplayTag& Tag, TFunction<void(const FEventContext&)> Handler)
	{
		Handles.Emplace(Tag, Bus->SubscribeNative(Tag, this, MoveTemp(Handler)));
	};
	auto Away = [this](const FEventContext&) { UpdateAway(); };
	Listen(SabotageTags::Event_Sabotage_CaseStarted, Away);
	Listen(SabotageTags::Event_Sabotage_Preparing, Away);
	Listen(SabotageTags::Event_Sabotage_Committed, Away);
	Listen(SabotageTags::Event_Sabotage_Interrupted, Away);
	Listen(SabotageTags::Event_Sabotage_Solved, [this](const FEventContext& Context) { UpdateAway(); HandleSolved(Context); });
	Listen(SabotageTags::Event_Sabotage_WrongAccusation, [this](const FEventContext& Context) { UpdateAway(); HandleWrongAccusation(Context); });
	Listen(SurvivorsTags::Event_Survivor_Met, [this](const FEventContext& Context) { HandleMet(Context); });
	Listen(SurvivorsTags::Event_Survivor_Answered, [this](const FEventContext& Context) { HandleAnswered(Context); });
	Listen(SurvivorsTags::Event_Survivor_NoAnswer, [this](const FEventContext& Context) { HandleNoAnswer(Context); });
}

FInstancedStruct USurvivorsSabotageBridge::CaptureState_Implementation() const
{
	FSurvivorsSabotageSaveData Data;
	Data.NotedAbsences = NotedAbsences.Array();
	return FInstancedStruct::Make(Data);
}

void USurvivorsSabotageBridge::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FSurvivorsSabotageSaveData* Data = InState.GetPtr<FSurvivorsSabotageSaveData>();
	if (!Data)
	{
		return;
	}
	NotedAbsences = TSet<FString>(Data->NotedAbsences);
	// Who is out of its hideout depends on the sabotage in progress, which may be restored after this.
	GetGameInstance()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		UpdateAway();
	}));
}

void USurvivorsSabotageBridge::Deinitialize()
{
	UGameInstance* GI = GetGameInstance();
	if (UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : Handles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	Handles.Reset();
	if (USurvivorsSubsystem* Survivors = GI ? GI->GetSubsystem<USurvivorsSubsystem>() : nullptr)
	{
		Survivors->OnSurvivorRegistered.Remove(RegisteredHandle);
	}
	Super::Deinitialize();
}

void USurvivorsSabotageBridge::UpdateAway()
{
	const USabotageSubsystem* Sabotage = GetGameInstance()->GetSubsystem<USabotageSubsystem>();
	const USurvivorsSubsystem* Survivors = GetGameInstance()->GetSubsystem<USurvivorsSubsystem>();
	if (!Sabotage || !Survivors)
	{
		return;
	}
	for (USurvivorComponent* Survivor : Survivors->GetLoadedSurvivors())
	{
		Survivor->SetAway(Sabotage->IsSuspectAway(Survivor->SurvivorId));
	}
}

void USurvivorsSabotageBridge::HandleSurvivorRegistered(USurvivorComponent* Survivor)
{
	const USabotageSubsystem* Sabotage = GetGameInstance()->GetSubsystem<USabotageSubsystem>();
	if (Survivor && Sabotage)
	{
		Survivor->SetAway(Sabotage->IsSuspectAway(Survivor->SurvivorId));
	}
}

void USurvivorsSabotageBridge::HandleMet(const FEventContext& Context)
{
	if (USabotageSubsystem* Sabotage = GetGameInstance()->GetSubsystem<USabotageSubsystem>())
	{
		Sabotage->RevealSuspect(Context.Name);
	}
}

void USurvivorsSabotageBridge::HandleAnswered(const FEventContext& Context)
{
	if (USabotageSubsystem* Sabotage = GetGameInstance()->GetSubsystem<USabotageSubsystem>())
	{
		Sabotage->RecordAlibi(Context.Name); // only counts while an act is being prepared
	}
}

void USurvivorsSabotageBridge::HandleNoAnswer(const FEventContext& Context)
{
	USabotageSubsystem* Sabotage = GetGameInstance()->GetSubsystem<USabotageSubsystem>();
	const USurvivorsSubsystem* Survivors = GetGameInstance()->GetSubsystem<USurvivorsSubsystem>();
	const USabotageCase* Case = Sabotage ? Sabotage->GetCase() : nullptr;
	const USurvivorComponent* Survivor = Survivors ? Survivors->FindSurvivor(Context.Name) : nullptr;
	if (!Case || !Survivor || !Sabotage->IsCaseActive() || !Case->FindSuspect(Context.Name))
	{
		return;
	}
	// Only an absence that should not be: a dead or departed survivor never answers anyway.
	const FSabotageAct Act = Sabotage->GetCurrentAct();
	if (!Survivor->IsAway() || Act.Phase != ESabotageActPhase::Preparing)
	{
		return;
	}
	const FString Key = FString::Printf(TEXT("%s|%d"), *Context.Name.ToString(), Act.Index);
	if (NotedAbsences.Contains(Key))
	{
		return;
	}
	NotedAbsences.Add(Key);
	Sabotage->RevealSuspect(Context.Name);
	Sabotage->AddNote(Context.Name, FText::Format(GameText::Get(TEXT("SurvivorsSabotage.Note.NoAnswer"),
		LOCTEXT("NoAnswer", "did not answer while sabotage {0} was being prepared")), FText::AsNumber(Act.Index + 1)));
}

void USurvivorsSabotageBridge::SetSurvivorState(FName SurvivorId, ESurvivorState NewState)
{
	USurvivorsSubsystem* Survivors = GetGameInstance()->GetSubsystem<USurvivorsSubsystem>();
	if (!Survivors || SurvivorId.IsNone())
	{
		return;
	}
	if (USurvivorComponent* Survivor = Survivors->FindSurvivor(SurvivorId))
	{
		if (NewState == ESurvivorState::Detained)
		{
			Survivor->Detain();
		}
		else
		{
			Survivor->MakeHostile();
		}
		return;
	}
	// Not loaded: change its saved state, it will load that way.
	FSurvivorSaveEntry Entry;
	Survivors->GetSavedEntry(SurvivorId, Entry);
	if (Entry.State != ESurvivorState::Dead && Entry.State != ESurvivorState::Gone)
	{
		Entry.State = NewState;
		Survivors->WriteEntry(SurvivorId, Entry);
	}
}

void USurvivorsSabotageBridge::HandleSolved(const FEventContext& Context)
{
	SetSurvivorState(Context.Name, ESurvivorState::Detained);
}

void USurvivorsSabotageBridge::HandleWrongAccusation(const FEventContext& Context)
{
	SetSurvivorState(Context.Name, ESurvivorState::Hostile);
}

#undef LOCTEXT_NAMESPACE
