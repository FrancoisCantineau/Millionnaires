#include "StorySubsystem.h"

#include "Core/GameplayEventContext.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "StoryArchiveLog.h"
#include "StoryArchiveSettings.h"
#include "StoryArchiveTags.h"
#include "StructUtils/InstancedStruct.h"
#include "TimerManager.h"

UStorySubsystem* UStorySubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UStorySubsystem>() : nullptr;
}

void UStorySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// The registry must exist before we register (subsystem init order is not guaranteed).
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("Story"), this);
	}
	const UStoryArchiveAsset* Story = GetArchive();
	if (!Bus || !Story)
	{
		return;
	}
	for (const FName& EventName : GetDefault<UStoryArchiveSettings>()->ReadEvents)
	{
		const FGameplayTag EventTag = FGameplayTag::RequestGameplayTag(EventName, /*ErrorIfNotFound*/ false);
		if (EventTag.IsValid())
		{
			Subscriptions.Emplace(EventTag, Bus->SubscribeNative(EventTag, this, [this](const FEventContext& Context)
			{
				FindFragment(Context.Name, Context.Instigator.Get());
			}));
		}
	}
	TArray<FGameplayTag> TriggerEvents;
	for (const FStoryFragment& Fragment : Story->Fragments)
	{
		if (Fragment.TriggerEvent.IsValid())
		{
			TriggerEvents.AddUnique(Fragment.TriggerEvent);
		}
	}
	for (const FGameplayTag& EventTag : TriggerEvents)
	{
		Subscriptions.Emplace(EventTag, Bus->SubscribeNative(EventTag, this, [this, EventTag](const FEventContext& Context)
		{
			HandleTrigger(EventTag, Context);
		}));
	}
}

void UStorySubsystem::Deinitialize()
{
	CancelPresentations();
	if (UGameplayEventBus* Bus = GetBus())
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Subscription : Subscriptions)
		{
			Bus->Unsubscribe(Subscription.Key, Subscription.Value);
		}
	}
	Subscriptions.Reset();
	Super::Deinitialize();
}

UGameplayEventBus* UStorySubsystem::GetBus() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UGameplayEventBus>() : nullptr;
}

UStoryArchiveAsset* UStorySubsystem::GetArchive() const
{
	if (!Archive)
	{
		const TSoftObjectPtr<UStoryArchiveAsset>& Asset = GetDefault<UStoryArchiveSettings>()->Archive;
		Archive = Asset.IsNull() ? nullptr : Asset.LoadSynchronous();
	}
	return Archive;
}

// --- Finding ------------------------------------------------------------------------------------

void UStorySubsystem::HandleTrigger(const FGameplayTag& EventTag, const FEventContext& Context)
{
	const UStoryArchiveAsset* Story = GetArchive();
	if (!Story)
	{
		return;
	}
	// Copies: finding one may publish events that come back here.
	const FGameplayTagContainer Carried = Context.AdditionalTags;
	AActor* const Who = Context.Instigator.Get();
	for (const FStoryFragment& Fragment : Story->Fragments)
	{
		if (Fragment.TriggerEvent != EventTag || !Carried.HasAllExact(Fragment.TriggerTags) || !FindFragment(Fragment.Id, Who))
		{
			continue;
		}
		// Nothing was read: nothing else teaches it.
		Teach(Fragment.Teaches, Who);
		if (Fragment.PresentationDelay <= 0.f)
		{
			Present(Fragment.Id);
		}
		else if (UGameInstance* GameInstance = GetGameInstance())
		{
			FTimerHandle Handle;
			GameInstance->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &UStorySubsystem::Present, Fragment.Id), Fragment.PresentationDelay, false);
			Pending.Add(Handle);
		}
	}
}

void UStorySubsystem::Present(FName FragmentId)
{
	const UStoryArchiveAsset* Story = GetArchive();
	if (const FStoryFragment* Fragment = Story ? Story->FindFragment(FragmentId) : nullptr)
	{
		OnFragmentPresented.Broadcast(*Fragment);
	}
}

void UStorySubsystem::CancelPresentations()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		for (FTimerHandle& Handle : Pending)
		{
			GameInstance->GetTimerManager().ClearTimer(Handle);
		}
	}
	Pending.Reset();
}

bool UStorySubsystem::FindFragment(FName FragmentId, AActor* Finder)
{
	const UStoryArchiveAsset* Story = GetArchive();
	const FStoryFragment* Fragment = Story && !FragmentId.IsNone() ? Story->FindFragment(FragmentId) : nullptr;
	if (!Fragment || HasFragment(FragmentId))
	{
		return false;
	}
	Data.Found.Add(FragmentId);
	UE_LOG(LogStoryArchive, Log, TEXT("Found %s (%d of %d)"), *FragmentId.ToString(), Data.Found.Num(), Story->Fragments.Num());

	OnFragmentFound.Broadcast(FragmentId);
	OnStoryChanged.Broadcast();
	if (UGameplayEventBus* Bus = GetBus())
	{
		Bus->PublishEventWithDetails(StoryArchiveTags::Event_Story_FragmentFound, Finder, Fragment->Threads, 0.f, FragmentId, Finder);
	}
	return true;
}

bool UStorySubsystem::IsLead(FName FragmentId) const
{
	const UStoryArchiveAsset* Story = GetArchive();
	const FStoryFragment* Fragment = Story ? Story->FindFragment(FragmentId) : nullptr;
	return Fragment && !Fragment->Lead.IsEmpty() && !HasFragment(FragmentId)
		&& Story->Fragments.ContainsByPredicate([this, FragmentId](const FStoryFragment& Other)
		{
			return HasFragment(Other.Id) && Other.PointsTo.Contains(FragmentId);
		});
}

TArray<const FStoryFragment*> UStorySubsystem::GetFound(const FGameplayTag& Thread) const
{
	TArray<const FStoryFragment*> Result;
	if (const UStoryArchiveAsset* Story = GetArchive())
	{
		for (const FStoryFragment& Fragment : Story->Fragments)
		{
			if (HasFragment(Fragment.Id) && (!Thread.IsValid() || Fragment.Threads.HasTagExact(Thread)))
			{
				Result.Add(&Fragment);
			}
		}
	}
	// TArray::Sort hands references to what the pointers point to.
	Result.StableSort([](const FStoryFragment& A, const FStoryFragment& B) { return A.Order < B.Order; });
	return Result;
}

TArray<const FStoryFragment*> UStorySubsystem::GetLeads(const FGameplayTag& Thread) const
{
	TArray<const FStoryFragment*> Result;
	if (const UStoryArchiveAsset* Story = GetArchive())
	{
		for (const FStoryFragment& Fragment : Story->Fragments)
		{
			if ((!Thread.IsValid() || Fragment.Threads.HasTagExact(Thread)) && IsLead(Fragment.Id))
			{
				Result.Add(&Fragment);
			}
		}
	}
	return Result;
}

// --- Threads ------------------------------------------------------------------------------------

int32 UStorySubsystem::GetThreadFound(FGameplayTag Thread) const
{
	return Thread.IsValid() ? GetFound(Thread).Num() : 0;
}

EStoryThreadState UStorySubsystem::GetThreadState(FGameplayTag Thread) const
{
	const UStoryArchiveAsset* Story = GetArchive();
	const FStoryThread* Def = Story ? Story->FindThread(Thread) : nullptr;
	if (!Def)
	{
		return EStoryThreadState::Unknown;
	}
	if (Data.Deduced.HasTagExact(Thread))
	{
		return EStoryThreadState::Deduced;
	}
	const int32 Found = GetThreadFound(Thread);
	if (Found == 0)
	{
		return EStoryThreadState::Unknown;
	}
	const bool bMissing = Def->Must.ContainsByPredicate([this](const FName& Id) { return !HasFragment(Id); });
	return Found >= Def->Needed && !bMissing ? EStoryThreadState::Ready : EStoryThreadState::Open;
}

bool UStorySubsystem::Deduce(FGameplayTag Thread, AActor* Who)
{
	if (GetThreadState(Thread) != EStoryThreadState::Ready)
	{
		return false;
	}
	Data.Deduced.AddTag(Thread);
	UE_LOG(LogStoryArchive, Log, TEXT("Deduced %s"), *Thread.ToString());

	OnThreadDeduced.Broadcast(Thread);
	OnStoryChanged.Broadcast();
	if (UGameplayEventBus* Bus = GetBus())
	{
		Bus->PublishEventWithDetails(StoryArchiveTags::Event_Story_Deduced, Who, FGameplayTagContainer(Thread), 0.f, NAME_None, Who);
	}
	if (const FStoryThread* Def = GetArchive()->FindThread(Thread))
	{
		Teach(Def->Teaches, Who);
	}
	return true;
}

void UStorySubsystem::Teach(const FGameplayTagContainer& Knowledge, AActor* Who) const
{
	const FGameplayTag Learned = FGameplayTag::RequestGameplayTag(GetDefault<UStoryArchiveSettings>()->KnowledgeEvent, /*ErrorIfNotFound*/ false);
	UGameplayEventBus* Bus = GetBus();
	if (Bus && Learned.IsValid() && !Knowledge.IsEmpty())
	{
		Bus->PublishEventWithDetails(Learned, Who, Knowledge, 0.f, NAME_None, Who);
	}
}

// --- Save ---------------------------------------------------------------------------------------

void UStorySubsystem::ResetStory()
{
	CancelPresentations();
	Data = FStorySaveData();
	OnStoryChanged.Broadcast();
}

FInstancedStruct UStorySubsystem::CaptureState_Implementation() const
{
	return FInstancedStruct::Make(Data);
}

void UStorySubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FStorySaveData* Saved = InState.GetPtr<FStorySaveData>())
	{
		CancelPresentations();
		Data = *Saved;
		OnStoryChanged.Broadcast();
	}
}

// --- Console ------------------------------------------------------------------------------------

#if !UE_BUILD_SHIPPING

static FAutoConsoleCommandWithWorldAndArgs GStoryStatusCmd(
	TEXT("story.status"),
	TEXT("story.status: every question, what was found of it, and what is still to find."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		const UStorySubsystem* StoryState = UStorySubsystem::Get(World);
		const UStoryArchiveAsset* Story = StoryState ? StoryState->GetArchive() : nullptr;
		if (!Story)
		{
			UE_LOG(LogStoryArchive, Display, TEXT("No story: Project Settings > Game > Story Archive > Archive."));
			return;
		}
		for (const FStoryThread& Thread : Story->Threads)
		{
			UE_LOG(LogStoryArchive, Display, TEXT("%s | %s | %d found, %d needed"), *Thread.Tag.ToString(),
				*UEnum::GetValueAsString(StoryState->GetThreadState(Thread.Tag)), StoryState->GetThreadFound(Thread.Tag), Thread.Needed);
		}
		for (const FStoryFragment& Fragment : Story->Fragments)
		{
			UE_LOG(LogStoryArchive, Display, TEXT("  %s %s | %s | %s"), StoryState->HasFragment(Fragment.Id) ? TEXT("[x]") : (StoryState->IsLead(Fragment.Id) ? TEXT("[?]") : TEXT("[ ]")),
				*Fragment.Id.ToString(), *UEnum::GetValueAsString(Fragment.Kind), *Fragment.Zone.ToString());
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GStoryFindCmd(
	TEXT("story.find"),
	TEXT("story.find <id|all>: the player has this fragment."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UStorySubsystem* StoryState = UStorySubsystem::Get(World);
		const UStoryArchiveAsset* Story = StoryState ? StoryState->GetArchive() : nullptr;
		if (!Story || Args.Num() == 0)
		{
			return;
		}
		for (const FStoryFragment& Fragment : Story->Fragments)
		{
			if (Args[0].Equals(TEXT("all"), ESearchCase::IgnoreCase) || Fragment.Id == FName(*Args[0]))
			{
				StoryState->FindFragment(Fragment.Id);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GStoryDeduceCmd(
	TEXT("story.deduce"),
	TEXT("story.deduce <thread tag|all>: puts together what can be."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UStorySubsystem* StoryState = UStorySubsystem::Get(World);
		const UStoryArchiveAsset* Story = StoryState ? StoryState->GetArchive() : nullptr;
		if (!Story || Args.Num() == 0)
		{
			return;
		}
		for (const FStoryThread& Thread : Story->Threads)
		{
			if (Args[0].Equals(TEXT("all"), ESearchCase::IgnoreCase) || Thread.Tag.ToString() == Args[0])
			{
				StoryState->Deduce(Thread.Tag);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GStoryResetCmd(
	TEXT("story.reset"),
	TEXT("story.reset: nothing found, nothing understood."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UStorySubsystem* StoryState = UStorySubsystem::Get(World))
		{
			StoryState->ResetStory();
		}
	}));

#endif // !UE_BUILD_SHIPPING
