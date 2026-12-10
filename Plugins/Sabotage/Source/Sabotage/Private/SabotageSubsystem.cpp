#include "SabotageSubsystem.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "Internationalization/Text.h"
#include "SabotageCase.h"
#include "SabotageLog.h"
#include "SabotageSettings.h"
#include "SabotageSite.h"
#include "SabotageTags.h"
#include "StructUtils/InstancedStruct.h"
#include "Text/GameTextSettings.h"
#include "Time/GameClockSubsystem.h"

#define LOCTEXT_NAMESPACE "Sabotage"

namespace SabotagePrivate
{
	/** Weighted pick among Weights (> 0). INDEX_NONE if all are 0. */
	static int32 PickWeighted(const TArray<float>& Weights)
	{
		float Total = 0.f;
		for (const float W : Weights)
		{
			Total += FMath::Max(W, 0.f);
		}
		if (Total <= 0.f)
		{
			return INDEX_NONE;
		}
		float Roll = FMath::FRandRange(0.f, Total);
		for (int32 Index = 0; Index < Weights.Num(); ++Index)
		{
			const float W = FMath::Max(Weights[Index], 0.f);
			if (W <= 0.f)
			{
				continue;
			}
			if (Roll <= W)
			{
				return Index;
			}
			Roll -= W;
		}
		for (int32 Index = Weights.Num() - 1; Index >= 0; --Index)
		{
			if (Weights[Index] > 0.f)
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	/** Wait before the next act: random in the case's interval, shorter after each act. */
	static double ComputeInterval(const USabotageCase& Case, int32 ActsDone)
	{
		const double Min = FMath::Min(Case.IntervalSeconds.X, Case.IntervalSeconds.Y);
		const double Max = FMath::Max(Case.IntervalSeconds.X, Case.IntervalSeconds.Y);
		const double Scale = FMath::Pow(static_cast<double>(Case.IntervalScalePerAct), static_cast<double>(ActsDone));
		return FMath::Max(30.0, FMath::FRandRange(Min, Max) * Scale);
	}

	template <typename T>
	static const T* PickRandom(const TArray<T>& Items)
	{
		return Items.Num() > 0 ? &Items[FMath::RandRange(0, Items.Num() - 1)] : nullptr;
	}
}

// ---------------------------------------------------------------------------------------------
// Lifetime
// ---------------------------------------------------------------------------------------------

void USabotageSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameClockSubsystem* Clock = Collection.InitializeDependency<UGameClockSubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("Sabotage"), this);
	}
	if (Clock)
	{
		Clock->OnTimeRebased.AddDynamic(this, &USabotageSubsystem::HandleClockRebased);
	}
	KnowledgeTag = FGameplayTag::RequestGameplayTag(GetDefault<USabotageSettings>()->KnowledgeEventTag, /*ErrorIfNotFound*/ false);
	if (Bus && KnowledgeTag.IsValid())
	{
		KnowledgeHandle = Bus->SubscribeNative(KnowledgeTag, this, [this](const FEventContext& Context)
		{
			HandleKnowledge(Context);
		});
	}
}

void USabotageSubsystem::Deinitialize()
{
	CancelSchedules();
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGameClockSubsystem* Clock = GI->GetSubsystem<UGameClockSubsystem>())
		{
			Clock->OnTimeRebased.RemoveDynamic(this, &USabotageSubsystem::HandleClockRebased);
		}
		if (UGameplayEventBus* Bus = GI->GetSubsystem<UGameplayEventBus>())
		{
			if (KnowledgeTag.IsValid())
			{
				Bus->Unsubscribe(KnowledgeTag, KnowledgeHandle);
			}
		}
	}
	Sites.Empty();
	Super::Deinitialize();
}

USabotageSubsystem* USabotageSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<USabotageSubsystem>() : nullptr;
}

double USabotageSubsystem::Now() const
{
	const UGameInstance* GI = GetGameInstance();
	const UGameClockSubsystem* Clock = GI ? GI->GetSubsystem<UGameClockSubsystem>() : nullptr;
	return Clock ? Clock->GetGameTimeSeconds() : 0.0;
}

// ---------------------------------------------------------------------------------------------
// Case
// ---------------------------------------------------------------------------------------------

bool USabotageSubsystem::StartCase(USabotageCase* Case, FName ForcedCulprit)
{
	if (!Case || Case->Suspects.Num() == 0)
	{
		UE_LOG(LogSabotage, Warning, TEXT("StartCase: no case or no suspects."));
		return false;
	}

	CancelSchedules();
	Data = FSabotageSaveData();
	CachedCase = Case;
	Data.Case = FSoftObjectPath(Case);

	if (!ForcedCulprit.IsNone() && Case->FindSuspect(ForcedCulprit))
	{
		Data.CulpritId = ForcedCulprit;
	}
	else
	{
		TArray<float> Weights;
		for (const FSabotageSuspect& Suspect : Case->Suspects)
		{
			Weights.Add(Suspect.CulpritWeight);
		}
		const int32 Picked = SabotagePrivate::PickWeighted(Weights);
		if (Picked != INDEX_NONE)
		{
			Data.CulpritId = Case->Suspects[Picked].SuspectId;
		}
	}
	if (Data.CulpritId.IsNone())
	{
		UE_LOG(LogSabotage, Warning, TEXT("StartCase %s: no suspect can be the culprit (all weights are 0)."), *Case->GetName());
		Data = FSabotageSaveData();
		return false;
	}

	for (const FSabotageSuspect& Suspect : Case->Suspects)
	{
		if (Suspect.bKnownFromStart)
		{
			Data.KnownSuspects.AddUnique(Suspect.SuspectId);
		}
	}
	Data.bActive = true;
	Data.NextActTime = Now() + Case->FirstActAfterSeconds;
	ScheduleNextAct();

	UE_LOG(LogSabotage, Log, TEXT("Case %s started: %d suspects, first act in %.0f s."), *Case->GetName(), Case->Suspects.Num(), Case->FirstActAfterSeconds);
	UE_LOG(LogSabotage, Verbose, TEXT("Culprit: %s"), *Data.CulpritId.ToString());
	Publish(SabotageTags::Event_Sabotage_CaseStarted, nullptr, FGameplayTagContainer(), 0.f, Case->GetFName());
	SyncSites();
	Changed();
	return true;
}

void USabotageSubsystem::EnsureCaseStarted()
{
	if (Data.bActive || Data.bSolved || Data.bLost || !Data.Case.IsNull())
	{
		return;
	}
	const USabotageSettings* Settings = GetDefault<USabotageSettings>();
	if (!Settings->bAutoStart || Settings->DefaultCase.IsNull())
	{
		return;
	}
	StartCase(Settings->DefaultCase.LoadSynchronous());
}

void USabotageSubsystem::StopCase()
{
	CancelSchedules();
	Data = FSabotageSaveData();
	CachedCase = nullptr;
	SyncSites();
	Changed();
}

USabotageCase* USabotageSubsystem::GetCase() const
{
	if (!CachedCase && Data.Case.IsValid())
	{
		const_cast<USabotageSubsystem*>(this)->CachedCase = Cast<USabotageCase>(Data.Case.TryLoad());
	}
	return CachedCase;
}

const FSabotageSuspect* USabotageSubsystem::FindSuspect(FName SuspectId) const
{
	const USabotageCase* Case = GetCase();
	return (Case && !SuspectId.IsNone()) ? Case->FindSuspect(SuspectId) : nullptr;
}

void USabotageSubsystem::FinishCase(bool bSolved)
{
	CancelSchedules();
	if (Data.CurrentAct.Phase == ESabotageActPhase::Preparing)
	{
		Data.CurrentAct.Phase = ESabotageActPhase::Interrupted;
		if (const TWeakObjectPtr<ASabotageSite>* Site = Sites.Find(Data.CurrentAct.SiteId))
		{
			if (Site->IsValid())
			{
				(*Site)->NotifyActEnded(Data.CurrentAct);
			}
		}
	}
	Data.bSolved = bSolved;
	Data.bLost = !bSolved;
	Debug(bSolved ? FString::Printf(TEXT("Sabotage solved: %s"), *GetSuspectDisplayName(Data.CulpritId).ToString())
		: FString::Printf(TEXT("Sabotage: the culprit got away (%s)"), *GetSuspectDisplayName(Data.CulpritId).ToString()), FColor::Green);
	Changed();
}

// ---------------------------------------------------------------------------------------------
// Acts
// ---------------------------------------------------------------------------------------------

double USabotageSubsystem::GetNextActTime() const
{
	return (IsCaseActive() && NextActHandle != 0) ? Data.NextActTime : -1.0;
}

bool USabotageSubsystem::IsSuspectAway(FName SuspectId) const
{
	return IsCaseActive() && !SuspectId.IsNone() && SuspectId == Data.CulpritId
		&& Data.CurrentAct.Phase == ESabotageActPhase::Preparing;
}

void USabotageSubsystem::ForceNextAct()
{
	if (!IsCaseActive() || Data.CurrentAct.Phase == ESabotageActPhase::Preparing)
	{
		return;
	}
	Data.NextActTime = Now();
	BeginAct();
}

void USabotageSubsystem::CancelSchedules()
{
	UGameInstance* GI = GetGameInstance();
	if (UGameClockSubsystem* Clock = GI ? GI->GetSubsystem<UGameClockSubsystem>() : nullptr)
	{
		Clock->CancelScheduled(NextActHandle);
		Clock->CancelScheduled(CommitHandle);
	}
	NextActHandle = 0;
	CommitHandle = 0;
}

void USabotageSubsystem::ScheduleNextAct()
{
	UGameInstance* GI = GetGameInstance();
	UGameClockSubsystem* Clock = GI ? GI->GetSubsystem<UGameClockSubsystem>() : nullptr;
	if (!Clock)
	{
		return;
	}
	Clock->CancelScheduled(NextActHandle);
	NextActHandle = 0;

	const USabotageCase* Case = GetCase();
	if (!IsCaseActive() || !Case || Case->Acts.Num() == 0 || Data.CurrentAct.Phase == ESabotageActPhase::Preparing)
	{
		return;
	}
	if (Case->MaxActs > 0 && Data.ActsDone >= Case->MaxActs)
	{
		return;
	}
	NextActHandle = Clock->ScheduleNativeAt(Data.NextActTime, this, [this]()
	{
		NextActHandle = 0;
		BeginAct();
	});
}

void USabotageSubsystem::ScheduleCommit()
{
	UGameInstance* GI = GetGameInstance();
	UGameClockSubsystem* Clock = GI ? GI->GetSubsystem<UGameClockSubsystem>() : nullptr;
	if (!Clock)
	{
		return;
	}
	Clock->CancelScheduled(CommitHandle);
	CommitHandle = 0;
	if (Data.CurrentAct.Phase != ESabotageActPhase::Preparing)
	{
		return;
	}
	CommitHandle = Clock->ScheduleNativeAt(Data.CurrentAct.CommitTime, this, [this]()
	{
		CommitHandle = 0;
		CommitAct();
	});
}

ASabotageSite* USabotageSubsystem::ChooseSite(const FSabotageActSpec& Spec, const FSabotageSuspect* Culprit) const
{
	TArray<ASabotageSite*> Candidates;
	TArray<float> Weights;
	for (const TPair<FName, TWeakObjectPtr<ASabotageSite>>& Pair : Sites)
	{
		ASabotageSite* Site = Pair.Value.Get();
		if (!Site || !Site->AcceptsAct(Spec.ActTag))
		{
			continue;
		}
		if (!Spec.Zones.IsEmpty() && !Site->Zone.MatchesAny(Spec.Zones))
		{
			continue;
		}
		float Weight = Site->Weight;
		if (Culprit && Site->Zone.MatchesAny(Culprit->PreferredZones))
		{
			Weight *= 3.f;
		}
		Candidates.Add(Site);
		Weights.Add(Weight);
	}
	const int32 Picked = SabotagePrivate::PickWeighted(Weights);
	return Picked != INDEX_NONE ? Candidates[Picked] : nullptr;
}

void USabotageSubsystem::BeginAct()
{
	USabotageCase* Case = GetCase();
	if (!IsCaseActive() || !Case || Data.CurrentAct.Phase == ESabotageActPhase::Preparing)
	{
		return;
	}

	TArray<float> Weights;
	for (const FSabotageActSpec& Spec : Case->Acts)
	{
		Weights.Add(Spec.Weight);
	}
	const int32 SpecIndex = SabotagePrivate::PickWeighted(Weights);
	if (SpecIndex == INDEX_NONE)
	{
		return;
	}
	const FSabotageActSpec& Spec = Case->Acts[SpecIndex];
	const FSabotageSuspect* Culprit = FindSuspect(Data.CulpritId);
	ASabotageSite* Site = ChooseSite(Spec, Culprit);

	FSabotageAct Act;
	Act.Index = Data.ActsDone;
	Act.SpecIndex = SpecIndex;
	Act.ActTag = Spec.ActTag;
	if (Site)
	{
		Act.SiteId = Site->GetSiteId();
		Act.Zone = Site->Zone;
	}
	else
	{
		// No loaded site fits: the act still happens (in a zone the player is not in). Its clue waits
		// for a site of that zone to load.
		TArray<FGameplayTag> Zones;
		(Spec.Zones.IsEmpty() && Culprit ? Culprit->PreferredZones : Spec.Zones).GetGameplayTagArray(Zones);
		if (const FGameplayTag* Zone = SabotagePrivate::PickRandom(Zones))
		{
			Act.Zone = *Zone;
		}
	}
	Act.Phase = ESabotageActPhase::Preparing;
	Act.PrepareStartTime = Now();
	Act.CommitTime = Act.PrepareStartTime + Spec.PreparationSeconds;
	Data.CurrentAct = Act;
	ScheduleCommit();

	if (Site)
	{
		Site->NotifyPreparing(Act);
	}
	FGameplayTagContainer Tags;
	Tags.AddTag(Act.ActTag);
	if (Act.Zone.IsValid())
	{
		Tags.AddTag(Act.Zone);
	}
	Publish(SabotageTags::Event_Sabotage_Preparing, Site, Tags, Spec.PreparationSeconds, Act.GetActId());
	UE_LOG(LogSabotage, Log, TEXT("Act %d (%s) prepared at %s, zone %s, in %.0f s."), Act.Index, *Act.ActTag.ToString(),
		*Act.SiteId.ToString(), *Act.Zone.ToString(), Spec.PreparationSeconds);
	Debug(FString::Printf(TEXT("[Sabotage] Act %d being prepared: %s (%s)"), Act.Index, *Act.ActTag.ToString(), *Act.Zone.ToString()));
	Changed();
}

void USabotageSubsystem::CommitAct()
{
	USabotageCase* Case = GetCase();
	if (!Case || Data.CurrentAct.Phase != ESabotageActPhase::Preparing)
	{
		return;
	}
	FSabotageAct& Act = Data.CurrentAct;
	Act.Phase = ESabotageActPhase::Committed;
	Data.ActsDone++;

	const FGameplayTag Trait = PickTraitToReveal(/*bAvoidPendingClues*/ true);
	if (Trait.IsValid())
	{
		FSabotagePlacedClue& Clue = Data.Clues.AddDefaulted_GetRef();
		Clue.ClueId = FName(*FString::Printf(TEXT("Clue%d"), Act.Index));
		Clue.SiteId = Act.SiteId;
		Clue.Zone = Act.Zone;
		Clue.Trait = Trait;
		Clue.ActIndex = Act.Index;
	}

	Data.NextActTime = Now() + SabotagePrivate::ComputeInterval(*Case, Data.ActsDone);

	ASabotageSite* Site = nullptr;
	if (const TWeakObjectPtr<ASabotageSite>* Found = Sites.Find(Act.SiteId))
	{
		Site = Found->Get();
	}
	if (Site)
	{
		Site->NotifyActEnded(Act);
	}
	SyncSites();

	FGameplayTagContainer Tags;
	Tags.AddTag(Act.ActTag);
	if (Act.Zone.IsValid())
	{
		Tags.AddTag(Act.Zone);
	}
	Publish(SabotageTags::Event_Sabotage_Committed, Site, Tags, 0.f, Act.GetActId());
	UE_LOG(LogSabotage, Log, TEXT("Act %d committed (%s, %s). Next in %.0f s."), Act.Index, *Act.ActTag.ToString(), *Act.Zone.ToString(), Data.NextActTime - Now());
	Debug(FString::Printf(TEXT("[Sabotage] Act %d committed: %s (%s)"), Act.Index, *Act.ActTag.ToString(), *Act.Zone.ToString()), FColor::Red);
	ScheduleNextAct();
	Changed();
}

void USabotageSubsystem::InterruptAct(ASabotageSite* Site, AActor* Witness)
{
	USabotageCase* Case = GetCase();
	if (!Case || !Site || !IsCaseActive() || Data.CurrentAct.Phase != ESabotageActPhase::Preparing
		|| Site->GetSiteId() != Data.CurrentAct.SiteId)
	{
		return;
	}
	UGameInstance* GI = GetGameInstance();
	if (UGameClockSubsystem* Clock = GI ? GI->GetSubsystem<UGameClockSubsystem>() : nullptr)
	{
		Clock->CancelScheduled(CommitHandle);
	}
	CommitHandle = 0;

	Data.CurrentAct.Phase = ESabotageActPhase::Interrupted;
	Data.ActsDone++;
	const int32 ActIndex = Data.CurrentAct.Index;
	for (int32 Count = 0; Count < Case->TraitsRevealedWhenCaught; ++Count)
	{
		const FGameplayTag Trait = PickTraitToReveal(/*bAvoidPendingClues*/ false);
		if (!Trait.IsValid())
		{
			break;
		}
		RevealTrait(Trait, ESabotageFactSource::CaughtInAct, ActIndex);
	}

	Data.NextActTime = Now() + SabotagePrivate::ComputeInterval(*Case, Data.ActsDone);

	Site->NotifyActEnded(Data.CurrentAct);
	FGameplayTagContainer Tags;
	Tags.AddTag(Data.CurrentAct.ActTag);
	if (Data.CurrentAct.Zone.IsValid())
	{
		Tags.AddTag(Data.CurrentAct.Zone);
	}
	Publish(SabotageTags::Event_Sabotage_Interrupted, Site, Tags, 0.f, Data.CurrentAct.GetActId());
	UE_LOG(LogSabotage, Log, TEXT("Act %d interrupted at %s by %s."), ActIndex, *Site->GetSiteId().ToString(), *GetNameSafe(Witness));
	Debug(FString::Printf(TEXT("[Sabotage] Caught in the act at %s!"), *Site->GetSiteId().ToString()), FColor::Green);
	ScheduleNextAct();
	Changed();
}

// ---------------------------------------------------------------------------------------------
// What the player learns
// ---------------------------------------------------------------------------------------------

bool USabotageSubsystem::IsTraitKnown(const FGameplayTag& Trait) const
{
	return Data.Facts.ContainsByPredicate([&Trait](const FSabotageFact& Fact) { return Fact.Trait == Trait; });
}

FGameplayTag USabotageSubsystem::PickTraitToReveal(bool bAvoidPendingClues) const
{
	// bAvoidPendingClues (a clue to place): prefer a trait neither known nor waiting in another clue,
	// then any unknown one, then any of the culprit's (a redundant clue still confirms). Otherwise
	// (revealed right away): only unknown traits, none if all are known.
	const FSabotageSuspect* Culprit = FindSuspect(Data.CulpritId);
	if (!Culprit)
	{
		return FGameplayTag();
	}
	TArray<FGameplayTag> Unknown;
	TArray<FGameplayTag> Fresh;
	TArray<FGameplayTag> All;
	Culprit->Traits.GetGameplayTagArray(All);
	for (const FGameplayTag& Trait : All)
	{
		if (IsTraitKnown(Trait))
		{
			continue;
		}
		Unknown.Add(Trait);
		const bool bPending = Data.Clues.ContainsByPredicate([&Trait](const FSabotagePlacedClue& Clue) { return !Clue.bFound && Clue.Trait == Trait; });
		if (!bPending)
		{
			Fresh.Add(Trait);
		}
	}
	if (bAvoidPendingClues)
	{
		for (const TArray<FGameplayTag>* List : { &Fresh, &Unknown, &All })
		{
			if (const FGameplayTag* Picked = SabotagePrivate::PickRandom(*List))
			{
				return *Picked;
			}
		}
		return FGameplayTag();
	}
	const FGameplayTag* Picked = SabotagePrivate::PickRandom(Unknown);
	return Picked ? *Picked : FGameplayTag();
}

bool USabotageSubsystem::RevealTrait(FGameplayTag Trait, ESabotageFactSource Source, int32 ActIndex)
{
	const FSabotageSuspect* Culprit = FindSuspect(Data.CulpritId);
	if (!Data.bActive || !Trait.IsValid() || !Culprit || !Culprit->Traits.HasTagExact(Trait) || IsTraitKnown(Trait))
	{
		return false;
	}
	FSabotageFact& Fact = Data.Facts.AddDefaulted_GetRef();
	Fact.Trait = Trait;
	Fact.Source = Source;
	Fact.ActIndex = ActIndex;

	FGameplayTagContainer Tags;
	Tags.AddTag(Trait);
	const UEnum* SourceEnum = StaticEnum<ESabotageFactSource>();
	Publish(SabotageTags::Event_Sabotage_Revealed, nullptr, Tags, 0.f, FName(*SourceEnum->GetNameStringByValue(static_cast<int64>(Source))));
	const USabotageCase* Case = GetCase();
	Debug(FString::Printf(TEXT("[Sabotage] Known: the culprit %s"), Case ? *Case->GetTraitLabel(Trait).ToString() : *Trait.ToString()), FColor::Cyan);
	Changed();
	return true;
}

bool USabotageSubsystem::RevealHint(ESabotageFactSource Source)
{
	if (!IsCaseActive())
	{
		return false;
	}
	return RevealTrait(PickTraitToReveal(/*bAvoidPendingClues*/ false), Source, -1);
}

void USabotageSubsystem::ExamineClue(FName ClueId, AActor* Examiner)
{
	FSabotagePlacedClue* Clue = Data.Clues.FindByPredicate([ClueId](const FSabotagePlacedClue& Each) { return Each.ClueId == ClueId; });
	if (!Clue || Clue->bFound)
	{
		return;
	}
	Clue->bFound = true;
	const FGameplayTag Trait = Clue->Trait;
	const int32 ActIndex = Clue->ActIndex;
	if (!RevealTrait(Trait, ESabotageFactSource::Clue, ActIndex))
	{
		Changed(); // already known: the clue only confirms it
	}
}

bool USabotageSubsystem::RecordAlibi(FName SuspectId)
{
	if (!IsCaseActive() || SuspectId.IsNone() || SuspectId == Data.CulpritId
		|| Data.CurrentAct.Phase != ESabotageActPhase::Preparing || !FindSuspect(SuspectId))
	{
		return false;
	}
	const int32 ActIndex = Data.CurrentAct.Index;
	const bool bKnown = Data.Alibis.ContainsByPredicate([SuspectId, ActIndex](const FSabotageAlibi& Alibi)
	{
		return Alibi.SuspectId == SuspectId && Alibi.ActIndex == ActIndex;
	});
	if (!bKnown)
	{
		FSabotageAlibi& Alibi = Data.Alibis.AddDefaulted_GetRef();
		Alibi.SuspectId = SuspectId;
		Alibi.ActIndex = ActIndex;
		Data.KnownSuspects.AddUnique(SuspectId);
		Debug(FString::Printf(TEXT("[Sabotage] Alibi: %s (act %d)"), *GetSuspectDisplayName(SuspectId).ToString(), ActIndex), FColor::Cyan);
		Changed();
	}
	return true;
}

bool USabotageSubsystem::IsRuledOut(const FSabotageSuspect& Suspect) const
{
	for (const FSabotageFact& Fact : Data.Facts)
	{
		if (!Suspect.Traits.HasTagExact(Fact.Trait))
		{
			return true;
		}
	}
	return Data.Alibis.ContainsByPredicate([&Suspect](const FSabotageAlibi& Alibi) { return Alibi.SuspectId == Suspect.SuspectId; });
}

bool USabotageSubsystem::RequestTestimony(FName SpeakerId, bool bWantsToLie, FSabotageTestimony& OutTestimony)
{
	const USabotageCase* Case = GetCase();
	const FSabotageSuspect* Culprit = FindSuspect(Data.CulpritId);
	if (!IsCaseActive() || !Case || !Culprit)
	{
		return false;
	}

	bool bLie = bWantsToLie || SpeakerId == Data.CulpritId;
	FGameplayTag Claimed;

	if (bLie)
	{
		// A liar frames one suspect still in play, always the same one for a given speaker (until it
		// is ruled out), and claims one of its traits the culprit does not have.
		const FSabotageSuspect* Target = nullptr;
		uint32 BestScore = MAX_uint32;
		for (const FSabotageSuspect& Suspect : Case->Suspects)
		{
			if (Suspect.SuspectId == Data.CulpritId || Suspect.SuspectId == SpeakerId || IsRuledOut(Suspect))
			{
				continue;
			}
			const uint32 Score = HashCombine(GetTypeHash(SpeakerId), GetTypeHash(Suspect.SuspectId));
			if (!Target || Score < BestScore)
			{
				Target = &Suspect;
				BestScore = Score;
			}
		}
		TArray<FGameplayTag> Candidates;
		if (Target)
		{
			for (const FGameplayTag& Trait : Target->Traits)
			{
				if (!Culprit->Traits.HasTagExact(Trait))
				{
					Candidates.Add(Trait);
				}
			}
		}
		if (Candidates.Num() == 0)
		{
			for (const FGameplayTag& Trait : Case->GetAllTraits())
			{
				if (!Culprit->Traits.HasTagExact(Trait))
				{
					Candidates.Add(Trait);
				}
			}
		}
		if (const FGameplayTag* Picked = SabotagePrivate::PickRandom(Candidates))
		{
			Claimed = *Picked;
		}
		else
		{
			bLie = false; // nothing false to say
		}
	}

	if (!bLie)
	{
		TArray<FGameplayTag> All;
		Culprit->Traits.GetGameplayTagArray(All);
		TArray<FGameplayTag> NotSaid;
		TArray<FGameplayTag> Unknown;
		for (const FGameplayTag& Trait : All)
		{
			if (IsTraitKnown(Trait))
			{
				continue;
			}
			Unknown.Add(Trait);
			const bool bSaid = Data.Testimonies.ContainsByPredicate([&Trait](const FSabotageTestimony& T) { return T.ClaimedTrait == Trait; });
			if (!bSaid)
			{
				NotSaid.Add(Trait);
			}
		}
		for (const TArray<FGameplayTag>* List : { &NotSaid, &Unknown, &All })
		{
			if (const FGameplayTag* Picked = SabotagePrivate::PickRandom(*List))
			{
				Claimed = *Picked;
				break;
			}
		}
	}
	if (!Claimed.IsValid())
	{
		return false;
	}

	FSabotageTestimony& Testimony = Data.Testimonies.AddDefaulted_GetRef();
	Testimony.SpeakerId = SpeakerId;
	Testimony.ClaimedTrait = Claimed;
	Testimony.bTruthful = !bLie;
	OutTestimony = Testimony;

	FGameplayTagContainer Tags;
	Tags.AddTag(Claimed);
	Publish(SabotageTags::Event_Sabotage_Testimony, nullptr, Tags, 0.f, SpeakerId);
	UE_LOG(LogSabotage, Verbose, TEXT("Testimony of %s: %s (%s)."), *SpeakerId.ToString(), *Claimed.ToString(), bLie ? TEXT("lie") : TEXT("true"));
	Changed();
	return true;
}

void USabotageSubsystem::AddNote(FName SuspectId, FText Text)
{
	if (Text.IsEmpty())
	{
		return;
	}
	FSabotageNote& Note = Data.Notes.AddDefaulted_GetRef();
	Note.SuspectId = SuspectId;
	Note.Text = Text;
	Changed();
}

void USabotageSubsystem::RevealSuspect(FName SuspectId)
{
	if (FindSuspect(SuspectId) && !Data.KnownSuspects.Contains(SuspectId))
	{
		Data.KnownSuspects.Add(SuspectId);
		Changed();
	}
}

void USabotageSubsystem::HandleKnowledge(const FEventContext& Context)
{
	for (const FGameplayTag& Tag : Context.AdditionalTags)
	{
		if (Tag.MatchesTag(SabotageTags::Sabotage_Hint))
		{
			RevealHint(ESabotageFactSource::Document);
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Accusing
// ---------------------------------------------------------------------------------------------

bool USabotageSubsystem::Accuse(FName SuspectId, AActor* Accuser)
{
	const USabotageCase* Case = GetCase();
	if (!IsCaseActive() || !Case || !FindSuspect(SuspectId) || Data.Accused.Contains(SuspectId))
	{
		return false;
	}
	Data.KnownSuspects.AddUnique(SuspectId);

	if (SuspectId == Data.CulpritId)
	{
		FinishCase(/*bSolved*/ true);
		Publish(SabotageTags::Event_Sabotage_Solved, Accuser, FGameplayTagContainer(), 0.f, SuspectId);
		return true;
	}

	Data.Accused.Add(SuspectId);
	if (Data.CurrentAct.Phase != ESabotageActPhase::Preparing)
	{
		const double Remaining = FMath::Max(Data.NextActTime - Now(), 0.0);
		Data.NextActTime = Now() + Remaining * Case->WrongAccusationDelayScale;
		ScheduleNextAct();
	}
	const bool bCaseLost = Case->MaxWrongAccusations > 0 && Data.Accused.Num() >= Case->MaxWrongAccusations;
	Publish(SabotageTags::Event_Sabotage_WrongAccusation, Accuser, FGameplayTagContainer(), bCaseLost ? 1.f : 0.f, SuspectId);
	Debug(FString::Printf(TEXT("[Sabotage] Wrong accusation: %s"), *GetSuspectDisplayName(SuspectId).ToString()), FColor::Red);
	if (bCaseLost)
	{
		FinishCase(/*bSolved*/ false);
	}
	Changed();
	return false;
}

// ---------------------------------------------------------------------------------------------
// Board
// ---------------------------------------------------------------------------------------------

ESabotageSuspectStatus USabotageSubsystem::GetSuspectStatus(FName SuspectId) const
{
	const FSabotageSuspect* Suspect = FindSuspect(SuspectId);
	if (!Suspect)
	{
		return ESabotageSuspectStatus::Unknown;
	}
	if (Data.bSolved && SuspectId == Data.CulpritId)
	{
		return ESabotageSuspectStatus::Culprit;
	}
	if (Data.Accused.Contains(SuspectId))
	{
		return ESabotageSuspectStatus::Accused;
	}
	if (!Data.KnownSuspects.Contains(SuspectId))
	{
		return ESabotageSuspectStatus::Unknown;
	}
	return IsRuledOut(*Suspect) ? ESabotageSuspectStatus::Cleared : ESabotageSuspectStatus::Suspect;
}

int32 USabotageSubsystem::CountRemainingSuspects() const
{
	const USabotageCase* Case = GetCase();
	int32 Count = 0;
	if (Case)
	{
		for (const FSabotageSuspect& Suspect : Case->Suspects)
		{
			Count += (!IsRuledOut(Suspect) && !Data.Accused.Contains(Suspect.SuspectId)) ? 1 : 0;
		}
	}
	return Count;
}

FText USabotageSubsystem::GetSuspectDisplayName(FName SuspectId) const
{
	const FSabotageSuspect* Suspect = FindSuspect(SuspectId);
	return (Suspect && !Suspect->DisplayName.IsEmpty()) ? Suspect->DisplayName : FText::FromName(SuspectId);
}

FText USabotageSubsystem::BuildBoardText() const
{
	const USabotageCase* Case = GetCase();
	if (!Case || (!Data.bActive && !Data.bSolved && !Data.bLost))
	{
		return GameText::Get(TEXT("Sabotage.Board.NoCase"), LOCTEXT("NoCase", "No investigation."));
	}

	FTextBuilder Builder;
	Builder.AppendLine(Case->Title.IsEmpty() ? GameText::Get(TEXT("Sabotage.Board.Title"), LOCTEXT("Title", "Investigation")) : Case->Title);
	if (Data.bSolved)
	{
		Builder.AppendLine(FText::Format(GameText::Get(TEXT("Sabotage.Board.Solved"), LOCTEXT("Solved", "Solved: {0}")), GetSuspectDisplayName(Data.CulpritId)));
	}
	else if (Data.bLost)
	{
		Builder.AppendLine(GameText::Get(TEXT("Sabotage.Board.Lost"), LOCTEXT("Lost", "The culprit got away.")));
	}

	Builder.AppendLine(FText::GetEmpty());
	Builder.AppendLine(GameText::Get(TEXT("Sabotage.Board.FactsHeader"), LOCTEXT("FactsHeader", "Known for sure:")));
	if (Data.Facts.Num() == 0)
	{
		Builder.AppendLine(GameText::Get(TEXT("Sabotage.Board.Nothing"), LOCTEXT("Nothing", "  nothing yet")));
	}
	for (const FSabotageFact& Fact : Data.Facts)
	{
		Builder.AppendLine(FText::Format(GameText::Get(TEXT("Sabotage.Board.Fact"), LOCTEXT("Fact", "  - The culprit {0}")), Case->GetTraitLabel(Fact.Trait)));
	}
	for (const FSabotageAlibi& Alibi : Data.Alibis)
	{
		Builder.AppendLine(FText::Format(GameText::Get(TEXT("Sabotage.Board.Alibi"), LOCTEXT("Alibi", "  - {0} was elsewhere during sabotage {1}")),
			GetSuspectDisplayName(Alibi.SuspectId), FText::AsNumber(Alibi.ActIndex + 1)));
	}

	if (Data.Testimonies.Num() > 0)
	{
		Builder.AppendLine(FText::GetEmpty());
		Builder.AppendLine(GameText::Get(TEXT("Sabotage.Board.TestimoniesHeader"), LOCTEXT("TestimoniesHeader", "Testimonies (unverified):")));
		for (const FSabotageTestimony& Testimony : Data.Testimonies)
		{
			Builder.AppendLine(FText::Format(GameText::Get(TEXT("Sabotage.Board.Testimony"), LOCTEXT("Testimony", "  - {0} claims the culprit {1}")),
				GetSuspectDisplayName(Testimony.SpeakerId), Case->GetTraitLabel(Testimony.ClaimedTrait)));
		}
	}

	if (Data.Notes.Num() > 0)
	{
		Builder.AppendLine(FText::GetEmpty());
		Builder.AppendLine(GameText::Get(TEXT("Sabotage.Board.NotesHeader"), LOCTEXT("NotesHeader", "Notes:")));
		for (const FSabotageNote& Note : Data.Notes)
		{
			Builder.AppendLine(Note.SuspectId.IsNone() ? FText::Format(LOCTEXT("NoteGeneral", "  - {0}"), Note.Text)
				: FText::Format(LOCTEXT("NoteSuspect", "  - {0}: {1}"), GetSuspectDisplayName(Note.SuspectId), Note.Text));
		}
	}

	Builder.AppendLine(FText::GetEmpty());
	Builder.AppendLine(GameText::Get(TEXT("Sabotage.Board.SuspectsHeader"), LOCTEXT("SuspectsHeader", "Suspects:")));
	for (const FName& SuspectId : Data.KnownSuspects)
	{
		FText Status;
		switch (GetSuspectStatus(SuspectId))
		{
		case ESabotageSuspectStatus::Cleared:
			Status = GameText::Get(TEXT("Sabotage.Status.Cleared"), LOCTEXT("StatusCleared", "ruled out"));
			break;
		case ESabotageSuspectStatus::Accused:
			Status = GameText::Get(TEXT("Sabotage.Status.Accused"), LOCTEXT("StatusAccused", "wrongly accused"));
			break;
		case ESabotageSuspectStatus::Culprit:
			Status = GameText::Get(TEXT("Sabotage.Status.Culprit"), LOCTEXT("StatusCulprit", "CULPRIT"));
			break;
		default:
			Status = GameText::Get(TEXT("Sabotage.Status.Suspect"), LOCTEXT("StatusSuspect", "suspect"));
			break;
		}
		Builder.AppendLine(FText::Format(LOCTEXT("SuspectLine", "  - {0}: {1}"), GetSuspectDisplayName(SuspectId), Status));
	}
	return Builder.ToText();
}

// ---------------------------------------------------------------------------------------------
// Sites
// ---------------------------------------------------------------------------------------------

void USabotageSubsystem::RegisterSite(ASabotageSite* Site)
{
	if (!Site)
	{
		return;
	}
	const FName SiteId = Site->GetSiteId();
	Sites.Add(SiteId, Site);

	// Clues of acts that happened in this zone while no site of it was loaded land here.
	for (FSabotagePlacedClue& Clue : Data.Clues)
	{
		if (!Clue.bFound && Clue.SiteId.IsNone() && Clue.Zone.IsValid() && Site->Zone.MatchesTag(Clue.Zone))
		{
			Clue.SiteId = SiteId;
		}
	}
	Site->SyncClues();
	if (Data.CurrentAct.Phase == ESabotageActPhase::Preparing && Data.CurrentAct.SiteId == SiteId && IsCaseActive())
	{
		Site->NotifyPreparing(Data.CurrentAct);
	}
}

void USabotageSubsystem::UnregisterSite(ASabotageSite* Site)
{
	if (Site)
	{
		const FName SiteId = Site->GetSiteId();
		const TWeakObjectPtr<ASabotageSite>* Registered = Sites.Find(SiteId);
		if (Registered && Registered->Get() == Site)
		{
			Sites.Remove(SiteId);
		}
	}
}

void USabotageSubsystem::SyncSites()
{
	for (const TPair<FName, TWeakObjectPtr<ASabotageSite>>& Pair : Sites)
	{
		if (ASabotageSite* Site = Pair.Value.Get())
		{
			for (FSabotagePlacedClue& Clue : Data.Clues)
			{
				if (!Clue.bFound && Clue.SiteId.IsNone() && Clue.Zone.IsValid() && Site->Zone.MatchesTag(Clue.Zone))
				{
					Clue.SiteId = Pair.Key;
				}
			}
			Site->SyncClues();
		}
	}
}

TArray<FSabotagePlacedClue> USabotageSubsystem::GetPendingCluesAt(FName SiteId) const
{
	TArray<FSabotagePlacedClue> Result;
	if (SiteId.IsNone())
	{
		return Result;
	}
	for (const FSabotagePlacedClue& Clue : Data.Clues)
	{
		if (!Clue.bFound && Clue.SiteId == SiteId)
		{
			Result.Add(Clue);
		}
	}
	return Result;
}

const FSabotagePlacedClue* USabotageSubsystem::FindClue(FName ClueId) const
{
	return Data.Clues.FindByPredicate([ClueId](const FSabotagePlacedClue& Clue) { return Clue.ClueId == ClueId; });
}

// ---------------------------------------------------------------------------------------------
// Clock, save, helpers
// ---------------------------------------------------------------------------------------------

void USabotageSubsystem::HandleClockRebased(double Delta)
{
	// Remaining delays stay the same (scheduled calls are moved by the clock itself).
	Data.NextActTime += Delta;
	Data.CurrentAct.PrepareStartTime += Delta;
	Data.CurrentAct.CommitTime += Delta;
}

FInstancedStruct USabotageSubsystem::CaptureState_Implementation() const
{
	FSabotageSaveData Saved = Data;
	const double Time = Now();
	Saved.NextActTime -= Time;
	Saved.CurrentAct.PrepareStartTime -= Time;
	Saved.CurrentAct.CommitTime -= Time;
	return FInstancedStruct::Make(Saved);
}

void USabotageSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FSabotageSaveData* Saved = InState.GetPtr<FSabotageSaveData>();
	if (!Saved)
	{
		return;
	}
	CancelSchedules();
	Data = *Saved;
	const double Time = Now();
	Data.NextActTime += Time;
	Data.CurrentAct.PrepareStartTime += Time;
	Data.CurrentAct.CommitTime += Time;
	CachedCase = nullptr;

	if (Data.CurrentAct.Phase == ESabotageActPhase::Preparing)
	{
		ScheduleCommit();
	}
	else
	{
		ScheduleNextAct();
	}
	SyncSites();
	Changed();
}

void USabotageSubsystem::Publish(const FGameplayTag& EventTag, AActor* Sender, const FGameplayTagContainer& Tags, float Magnitude, FName Name) const
{
	UGameInstance* GI = GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, Sender);
	Context.AdditionalTags = Tags;
	Context.Magnitude = Magnitude;
	Context.Name = Name;
	Bus->Broadcast(EventTag, Context);
}

void USabotageSubsystem::Debug(const FString& Message, const FColor& Color) const
{
	if (GetDefault<USabotageSettings>()->bDebugMessages && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 6.f, Color, Message);
	}
}

void USabotageSubsystem::Changed()
{
	OnCaseChanged.Broadcast();
}

#undef LOCTEXT_NAMESPACE
