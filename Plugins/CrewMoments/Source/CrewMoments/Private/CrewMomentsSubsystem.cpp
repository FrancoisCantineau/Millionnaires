#include "CrewMomentsSubsystem.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "CrewConversationSet.h"
#include "CrewMomentsLog.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "HAL/IConsoleManager.h"
#include "ItemDefinition.h"
#include "Modules/ModuleManager.h"
#include "StructUtils/InstancedStruct.h"
#include "Time/GameClockSubsystem.h"
#include "HAL/PlatformTime.h"

UCrewMomentsSubsystem* UCrewMomentsSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UCrewMomentsSubsystem>() : nullptr;
}

void UCrewMomentsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);
	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("CrewMoments"), this);
	}
	LoadConversationSets();

	// Knowledge learned elsewhere (a letter, a code) unlocks follow-up scenes. Soft link by name.
	KnowledgeTag = FGameplayTag::RequestGameplayTag(TEXT("Event.Knowledge.Learned"), /*ErrorIfNotFound*/ false);
	if (Bus && KnowledgeTag.IsValid())
	{
		TWeakObjectPtr<UCrewMomentsSubsystem> WeakThis(this);
		KnowledgeHandle = Bus->SubscribeNative(KnowledgeTag, this, [WeakThis](const FEventContext& Context)
		{
			if (UCrewMomentsSubsystem* Self = WeakThis.Get())
			{
				Self->Data.Knowledge.AppendTags(Context.AdditionalTags);
			}
		});
	}
}

void UCrewMomentsSubsystem::Deinitialize()
{
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		if (KnowledgeHandle.IsValid())
		{
			Bus->Unsubscribe(KnowledgeTag, KnowledgeHandle);
		}
	}
	CrewProvider = nullptr;
	Super::Deinitialize();
}

void UCrewMomentsSubsystem::LoadConversationSets()
{
	Sets.Reset();
	IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	TArray<FAssetData> Assets;
	AssetRegistry.GetAssetsByClass(UCrewConversationSet::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
	for (const FAssetData& Asset : Assets)
	{
		if (UCrewConversationSet* Set = Cast<UCrewConversationSet>(Asset.GetAsset()))
		{
			Sets.Add(Set);
		}
	}
	UE_LOG(LogCrewMoments, Log, TEXT("%d conversation set(s)."), Sets.Num());
}

// --- Crew -------------------------------------------------------------------------------------

void UCrewMomentsSubsystem::SetCrewProvider(UObject* Provider)
{
	CrewProvider = Provider && Provider->GetClass()->ImplementsInterface(UCrewMomentsCrew::StaticClass()) ? Provider : nullptr;
}

ICrewMomentsCrew* UCrewMomentsSubsystem::GetCrew() const
{
	return CrewProvider ? Cast<ICrewMomentsCrew>(CrewProvider.Get()) : nullptr;
}

TArray<FCrewMomentMember> UCrewMomentsSubsystem::GetAwakeCrew() const
{
	const ICrewMomentsCrew* Crew = GetCrew();
	return Crew ? Crew->GetCrewAboard().FilterByPredicate([](const FCrewMomentMember& M) { return M.bAwake; }) : TArray<FCrewMomentMember>();
}

bool UCrewMomentsSubsystem::FindMember(FName MemberId, FCrewMomentMember& OutMember) const
{
	if (const ICrewMomentsCrew* Crew = GetCrew())
	{
		for (const FCrewMomentMember& Member : Crew->GetCrewAboard())
		{
			if (Member.Id == MemberId)
			{
				OutMember = Member;
				return true;
			}
		}
	}
	return false;
}

// --- Knowledge and cooldowns ------------------------------------------------------------------

void UCrewMomentsSubsystem::Learn(const FGameplayTagContainer& Tags)
{
	FGameplayTagContainer New;
	for (const FGameplayTag& Tag : Tags)
	{
		if (Tag.IsValid() && !Data.Knowledge.HasTagExact(Tag))
		{
			New.AddTag(Tag);
		}
	}
	if (New.IsEmpty())
	{
		return;
	}
	Data.Knowledge.AppendTags(New);
	UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (Bus && KnowledgeTag.IsValid())
	{
		FEventContext Context;
		Context.EventTag = KnowledgeTag;
		Context.AdditionalTags = New;
		Bus->Broadcast(KnowledgeTag, Context);
	}
}

double UCrewMomentsSubsystem::GetNowSeconds() const
{
	if (const UGameClockSubsystem* Clock = UGameClockSubsystem::Get(this))
	{
		return Clock->GetGameTimeSeconds();
	}
	return FPlatformTime::Seconds();
}

bool UCrewMomentsSubsystem::IsOnCooldown(FGameplayTag Context) const
{
	const double* ReadyAt = Data.ReadyAt.Find(Context);
	return ReadyAt && GetNowSeconds() < *ReadyAt;
}

void UCrewMomentsSubsystem::StartCooldown(FGameplayTag Context, float Hours)
{
	if (!Context.IsValid() || Hours <= 0.f)
	{
		return;
	}
	const UGameClockSubsystem* Clock = UGameClockSubsystem::Get(this);
	const double Seconds = Clock ? Clock->HoursToGameSeconds(Hours) : Hours * 3600.0;
	Data.ReadyAt.Add(Context, GetNowSeconds() + Seconds);
}

// --- Scenes -----------------------------------------------------------------------------------

const FCrewScene* UCrewMomentsSubsystem::PickScene(const FGameplayTagContainer& Contexts, const TArray<FName>& Participants, FName FocusMember) const
{
	TArray<const FCrewScene*> Best;
	int64 BestRank = TNumericLimits<int64>::Lowest();
	for (const UCrewConversationSet* Set : Sets)
	{
		if (!Set)
		{
			continue;
		}
		for (const FCrewScene& Scene : Set->Scenes)
		{
			const bool bSeen = Data.SeenScenes.Contains(Scene.SceneId);
			if (Scene.Lines.Num() == 0 || (Scene.bOnce && bSeen) || !Scene.Contexts.HasAny(Contexts))
			{
				continue;
			}
			if (!Data.Knowledge.HasAll(Scene.RequiredKnowledge) || Data.Knowledge.HasAny(Scene.BlockedByKnowledge))
			{
				continue;
			}
			bool bCast = true;
			for (const FName& Required : Scene.RequiredMembers)
			{
				bCast &= Participants.Contains(Required);
			}
			if (!bCast)
			{
				continue;
			}
			// Unseen first, then about the focus member, then priority, then exact context match.
			const bool bAboutFocus = !FocusMember.IsNone() && Scene.RequiredMembers.Contains(FocusMember);
			const int64 Rank = (bSeen ? 0 : 1) * 1000000000LL + (bAboutFocus ? 1 : 0) * 100000000LL
				+ static_cast<int64>(Scene.Priority) * 10LL + (Scene.Contexts.HasAnyExact(Contexts) ? 1 : 0);
			if (Rank > BestRank)
			{
				BestRank = Rank;
				Best.Reset();
			}
			if (Rank == BestRank)
			{
				Best.Add(&Scene);
			}
		}
	}
	return Best.Num() > 0 ? Best[FMath::RandRange(0, Best.Num() - 1)] : nullptr;
}

void UCrewMomentsSubsystem::MarkSeen(const FCrewScene& Scene)
{
	if (!Scene.SceneId.IsNone())
	{
		Data.SeenScenes.AddUnique(Scene.SceneId);
	}
	Learn(Scene.Teaches);
}

// --- Records ----------------------------------------------------------------------------------

TArray<UItemDefinition*> UCrewMomentsSubsystem::GetRecords() const
{
	TArray<UItemDefinition*> Result;
	for (const TSoftObjectPtr<UItemDefinition>& Record : Data.Records)
	{
		if (UItemDefinition* Loaded = Record.LoadSynchronous())
		{
			Result.Add(Loaded);
		}
	}
	return Result;
}

void UCrewMomentsSubsystem::AddRecord(UItemDefinition* Record)
{
	if (Record)
	{
		Data.Records.AddUnique(TSoftObjectPtr<UItemDefinition>(Record));
	}
}

// --- Save and debug ---------------------------------------------------------------------------

FInstancedStruct UCrewMomentsSubsystem::CaptureState_Implementation() const
{
	return FInstancedStruct::Make(Data);
}

void UCrewMomentsSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FCrewMomentsSaveData* Saved = InState.GetPtr<FCrewMomentsSaveData>())
	{
		Data = *Saved;
	}
}

void UCrewMomentsSubsystem::DumpToLog() const
{
	UE_LOG(LogCrewMoments, Display, TEXT("Crew moments: provider %s, %d set(s), %d scene(s) seen, %d record(s), knowledge: %s"),
		GetCrew() ? TEXT("yes") : TEXT("NONE"), Sets.Num(), Data.SeenScenes.Num(), Data.Records.Num(), *Data.Knowledge.ToStringSimple());
	for (const FCrewMomentMember& Member : GetCrew() ? GetCrew()->GetCrewAboard() : TArray<FCrewMomentMember>())
	{
		UE_LOG(LogCrewMoments, Display, TEXT("  %s: stress %.2f, fatigue %.2f%s"), *Member.Id.ToString(), Member.Stress01, Member.Fatigue01, Member.bAwake ? TEXT("") : TEXT(" (asleep)"));
	}
	for (const TPair<FGameplayTag, double>& Pair : Data.ReadyAt)
	{
		UE_LOG(LogCrewMoments, Display, TEXT("  %s ready in %.0f s"), *Pair.Key.ToString(), FMath::Max(0.0, Pair.Value - GetNowSeconds()));
	}
}

static FAutoConsoleCommandWithWorldAndArgs GMomentsListCommand(
	TEXT("moments.list"),
	TEXT("Crew moments: provider, crew stress, scenes seen, records, knowledge, cooldowns."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (const UCrewMomentsSubsystem* Moments = UCrewMomentsSubsystem::Get(World))
		{
			Moments->DumpToLog();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GMomentsResetCommand(
	TEXT("moments.reset"),
	TEXT("Forgets cooldowns (moments.reset all: also scenes seen and knowledge)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UCrewMomentsSubsystem* Moments = UCrewMomentsSubsystem::Get(World))
		{
			FCrewMomentsSaveData Fresh;
			FInstancedStruct Current = Moments->CaptureState_Implementation();
			if (const FCrewMomentsSaveData* Data = Current.GetPtr<FCrewMomentsSaveData>())
			{
				Fresh = *Data;
			}
			Fresh.ReadyAt.Reset();
			if (Args.Num() > 0 && Args[0].Equals(TEXT("all"), ESearchCase::IgnoreCase))
			{
				Fresh.SeenScenes.Reset();
				Fresh.Knowledge.Reset();
			}
			Moments->RestoreState_Implementation(FInstancedStruct::Make(Fresh));
		}
	}));
