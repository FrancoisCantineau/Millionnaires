#include "SurvivorsSubsystem.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "StructUtils/InstancedStruct.h"
#include "SurvivorComponent.h"

void USurvivorsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);
	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("Survivors"), this);
	}
	KnowledgeTag = FGameplayTag::RequestGameplayTag(TEXT("Event.Knowledge.Learned"), /*ErrorIfNotFound*/ false);
	if (Bus && KnowledgeTag.IsValid())
	{
		KnowledgeHandle = Bus->SubscribeNative(KnowledgeTag, this, [this](const FEventContext& Context) { Data.Known.AppendTags(Context.AdditionalTags); });
	}
}

void USurvivorsSubsystem::Deinitialize()
{
	const UGameInstance* GI = GetGameInstance();
	if (UGameplayEventBus* Bus = GI && KnowledgeHandle.IsValid() ? GI->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		Bus->Unsubscribe(KnowledgeTag, KnowledgeHandle);
	}
	KnowledgeHandle.Reset();
	Super::Deinitialize();
}

USurvivorsSubsystem* USurvivorsSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<USurvivorsSubsystem>() : nullptr;
}

USurvivorComponent* USurvivorsSubsystem::FindSurvivor(FName SurvivorId) const
{
	const TWeakObjectPtr<USurvivorComponent>* Found = Loaded.Find(SurvivorId);
	return Found ? Found->Get() : nullptr;
}

TArray<USurvivorComponent*> USurvivorsSubsystem::GetLoadedSurvivors() const
{
	TArray<USurvivorComponent*> Result;
	for (const TPair<FName, TWeakObjectPtr<USurvivorComponent>>& Pair : Loaded)
	{
		if (USurvivorComponent* Survivor = Pair.Value.Get())
		{
			Result.Add(Survivor);
		}
	}
	return Result;
}

bool USurvivorsSubsystem::GetSavedEntry(FName SurvivorId, FSurvivorSaveEntry& OutEntry) const
{
	if (const FSurvivorSaveEntry* Entry = Data.Survivors.Find(SurvivorId))
	{
		OutEntry = *Entry;
		return true;
	}
	return false;
}

void USurvivorsSubsystem::WriteEntry(FName SurvivorId, const FSurvivorSaveEntry& Entry)
{
	if (!SurvivorId.IsNone())
	{
		Data.Survivors.Add(SurvivorId, Entry);
	}
}

void USurvivorsSubsystem::ResetAll()
{
	Data = FSurvivorsSaveData();
	for (USurvivorComponent* Survivor : GetLoadedSurvivors())
	{
		Survivor->ApplySavedState();
	}
}

void USurvivorsSubsystem::RegisterSurvivor(USurvivorComponent* Survivor)
{
	if (Survivor && !Survivor->SurvivorId.IsNone())
	{
		Loaded.Add(Survivor->SurvivorId, Survivor);
		OnSurvivorRegistered.Broadcast(Survivor);
	}
}

void USurvivorsSubsystem::UnregisterSurvivor(USurvivorComponent* Survivor)
{
	if (Survivor)
	{
		const TWeakObjectPtr<USurvivorComponent>* Found = Loaded.Find(Survivor->SurvivorId);
		if (Found && Found->Get() == Survivor)
		{
			Loaded.Remove(Survivor->SurvivorId);
		}
	}
}

FInstancedStruct USurvivorsSubsystem::CaptureState_Implementation() const
{
	return FInstancedStruct::Make(Data);
}

void USurvivorsSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FSurvivorsSaveData* Saved = InState.GetPtr<FSurvivorsSaveData>())
	{
		Data = *Saved;
		for (USurvivorComponent* Survivor : GetLoadedSurvivors())
		{
			Survivor->ApplySavedState();
		}
	}
}
