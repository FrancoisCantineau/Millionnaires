#include "AccessSubsystem.h"

#include "AccessControlTags.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Event/GameplayEventBus.h"
#include "StructUtils/InstancedStruct.h"
#include "Engine/GameInstance.h"

void UAccessSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("Access"), this);
	}
	if (Bus)
	{
		TWeakObjectPtr<UAccessSubsystem> WeakThis(this);
		LearnHandle = Bus->SubscribeNative(AccessControlTags::Event_Knowledge_Learned, this, [WeakThis](const FEventContext& Context)
		{
			if (UAccessSubsystem* Self = WeakThis.Get())
			{
				Self->HandleLearned(Context);
			}
		});
	}
}

void UAccessSubsystem::Deinitialize()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGameplayEventBus* Bus = GI->GetSubsystem<UGameplayEventBus>())
		{
			Bus->Unsubscribe(AccessControlTags::Event_Knowledge_Learned, LearnHandle);
		}
	}
	Super::Deinitialize();
}

void UAccessSubsystem::HandleLearned(const FEventContext& Context)
{
	for (const FGameplayTag& Tag : Context.AdditionalTags)
	{
		Learn(Tag);
	}
}

void UAccessSubsystem::Learn(FGameplayTag Knowledge)
{
	if (!Knowledge.IsValid() || KnownTags.HasTagExact(Knowledge))
	{
		return;
	}
	KnownTags.AddTag(Knowledge);
	OnKnowledgeLearned.Broadcast(Knowledge);
}

void UAccessSubsystem::MarkUnlocked(FName LockId)
{
	if (!LockId.IsNone())
	{
		UnlockedLocks.Add(LockId);
	}
}

void UAccessSubsystem::MarkLocked(FName LockId)
{
	UnlockedLocks.Remove(LockId);
}

void UAccessSubsystem::ResetAccess()
{
	KnownTags.Reset();
	UnlockedLocks.Reset();
	OnAccessRestored.Broadcast();
}

FInstancedStruct UAccessSubsystem::CaptureState_Implementation() const
{
	FAccessSaveData Data;
	Data.UnlockedLocks = UnlockedLocks.Array();
	Data.Knowledge = KnownTags;
	return FInstancedStruct::Make(Data);
}

void UAccessSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FAccessSaveData* Data = InState.GetPtr<FAccessSaveData>())
	{
		UnlockedLocks = TSet<FName>(Data->UnlockedLocks);
		KnownTags = Data->Knowledge;
		OnAccessRestored.Broadcast();
	}
}
