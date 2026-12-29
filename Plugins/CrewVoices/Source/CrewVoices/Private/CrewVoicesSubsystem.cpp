#include "CrewVoicesSubsystem.h"

#include "Core/GameplayEventContext.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "CrewVoiceBook.h"
#include "CrewVoicesLog.h"
#include "CrewVoicesSettings.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "StructUtils/InstancedStruct.h"
#include "Time/GameClockSubsystem.h"
#include "TimerManager.h"

namespace CrewVoicesPrivate
{
	constexpr float IdleTickSeconds = 5.f;
	/** A level that closes says no Event.Comms.Ended: after this long the message is over. */
	constexpr double LongestMessageSeconds = 60.0;

	/** Each thing a line is precisely about makes it this much likelier than a line that fits any moment. */
	constexpr float PreciseBoost = 5.f;
	constexpr float NeverSaidBoost = 4.f;
	constexpr float SameSpeakerPenalty = 0.35f;
	/** Someone the provider does not know (no stress to read). */
	constexpr float DefaultStress = 0.3f;

	/** The {words} of a line, without the braces. */
	void FindWords(const FString& Text, TArray<FString>& OutWords)
	{
		int32 From = 0;
		while (From < Text.Len())
		{
			const int32 Open = Text.Find(TEXT("{"), ESearchCase::CaseSensitive, ESearchDir::FromStart, From);
			const int32 Close = Open == INDEX_NONE ? INDEX_NONE : Text.Find(TEXT("}"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Open);
			if (Close == INDEX_NONE)
			{
				return;
			}
			OutWords.Add(Text.Mid(Open + 1, Close - Open - 1));
			From = Close + 1;
		}
	}
}

UCrewVoicesSubsystem* UCrewVoicesSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UCrewVoicesSubsystem>() : nullptr;
}

void UCrewVoicesSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	const UCrewVoicesSettings* Settings = GetDefault<UCrewVoicesSettings>();
	Book = Settings->bEnabled ? Settings->Book.LoadSynchronous() : nullptr;
	if (!Book)
	{
		UE_LOG(LogCrewVoices, Log, TEXT("No crew voice book (or turned off): the crew stays silent."));
		return;
	}
	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("CrewVoices"), this);
	}
	if (!Bus)
	{
		return;
	}

	const TWeakObjectPtr<UCrewVoicesSubsystem> WeakThis(this);
	const auto Listen = [this, Bus](const FGameplayTag& Tag, TFunction<void(const FEventContext&)> Callback)
	{
		if (Tag.IsValid()) // the plugin that sends it may be off
		{
			Subscriptions.Emplace(Tag, Bus->SubscribeNative(Tag, this, MoveTemp(Callback)));
		}
	};
	for (int32 Index = 0; Index < Book->Triggers.Num(); ++Index)
	{
		Listen(Book->Triggers[Index].Event, [WeakThis, Index](const FEventContext& Context)
		{
			if (UCrewVoicesSubsystem* Self = WeakThis.Get())
			{
				Self->HandleTrigger(Index, Context);
			}
		});
	}
	for (const FCrewVoiceHush& Hush : Book->Hushes)
	{
		Listen(Hush.Event, [WeakThis, Seconds = Hush.Seconds](const FEventContext& Context)
		{
			if (UCrewVoicesSubsystem* Self = WeakThis.Get())
			{
				Self->HushUntil = FPlatformTime::Seconds() + Seconds;
			}
		});
	}
	// Any voice on the radio breaks the silence, not only the crew's. Soft links by name.
	Listen(FGameplayTag::RequestGameplayTag(TEXT("Event.Comms.Started"), /*ErrorIfNotFound*/ false), [WeakThis](const FEventContext& Context)
	{
		if (UCrewVoicesSubsystem* Self = WeakThis.Get())
		{
			Self->NoteRadio(true);
		}
	});
	Listen(FGameplayTag::RequestGameplayTag(TEXT("Event.Comms.Ended"), /*ErrorIfNotFound*/ false), [WeakThis](const FEventContext& Context)
	{
		if (UCrewVoicesSubsystem* Self = WeakThis.Get())
		{
			Self->NoteRadio(false);
		}
	});

	if (!Book->IdleSituation.IsNone())
	{
		ScheduleSilence();
		GetGameInstance()->GetTimerManager().SetTimer(IdleTimer, FTimerDelegate::CreateUObject(this, &UCrewVoicesSubsystem::TickIdle),
			CrewVoicesPrivate::IdleTickSeconds, true);
	}
	UE_LOG(LogCrewVoices, Log, TEXT("Crew voices: %d character(s), %d trigger(s), %d entries."), Book->Characters.Num(), Book->Triggers.Num(), Book->Entries.Num());
}

void UCrewVoicesSubsystem::Deinitialize()
{
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (UGameplayEventBus* Bus = GI->GetSubsystem<UGameplayEventBus>())
		{
			for (const TPair<FGameplayTag, FDelegateHandle>& Subscription : Subscriptions)
			{
				Bus->Unsubscribe(Subscription.Key, Subscription.Value);
			}
		}
		GI->GetTimerManager().ClearTimer(IdleTimer);
		for (FTimerHandle& Timer : DelayTimers)
		{
			GI->GetTimerManager().ClearTimer(Timer);
		}
	}
	Subscriptions.Reset();
	DelayTimers.Reset();
	CastProvider = nullptr;
	Super::Deinitialize();
}

// --- What bridges tell --------------------------------------------------------------------------

void UCrewVoicesSubsystem::SetCastProvider(UObject* Provider)
{
	CastProvider = Provider && Provider->GetClass()->ImplementsInterface(UCrewVoicesCast::StaticClass()) ? Provider : nullptr;
}

void UCrewVoicesSubsystem::SetListener(FName Id, bool bStarter)
{
	ListenerId = Id;
	bListenerIsStarter = bStarter;
}

void UCrewVoicesSubsystem::SetPlayerPlace(ECrewVoicePlace NewPlace)
{
	if (Place != NewPlace)
	{
		Place = NewPlace;
		ScheduleSilence();
	}
}

void UCrewVoicesSubsystem::SetTopic(const FGameplayTagContainer& NewTopic)
{
	Topic = NewTopic;
}

// --- Reactions ----------------------------------------------------------------------------------

void UCrewVoicesSubsystem::HandleTrigger(int32 TriggerIndex, const FEventContext& Context)
{
	const double Now = FPlatformTime::Seconds();
	if (!Book || !Book->Triggers.IsValidIndex(TriggerIndex) || Now < QuietUntil)
	{
		return;
	}
	const FCrewVoiceTrigger& Trigger = Book->Triggers[TriggerIndex];
	CountTime(Trigger.Situation, Context.AdditionalTags);

	const bool bCertain = Trigger.bFirstIsCertain && GetTimes(Trigger.Situation, FGameplayTag()) == 1;
	const float Chance = Trigger.Chance >= 1.f || Trigger.Chance <= 0.f ? Trigger.Chance : Trigger.Chance * GetDefault<UCrewVoicesSettings>()->Talkativeness;
	if (!bCertain && FMath::FRand() >= Chance)
	{
		return;
	}

	FCrewVoiceRequest Request;
	Request.Situation = Trigger.Situation;
	Request.About = Context.AdditionalTags;
	Request.Priority = Trigger.Priority;
	if (Book->FindCharacter(Context.Name)) // some events name something else: a node, a quest
	{
		Request.Subject = Context.Name;
	}

	const UGameInstance* GI = GetGameInstance();
	if (Trigger.DelaySeconds <= 0.f || !GI)
	{
		FireTrigger(TriggerIndex, Request, Now);
		return;
	}
	FTimerManager& Timers = GI->GetTimerManager();
	DelayTimers.RemoveAll([&Timers](const FTimerHandle& Timer) { return !Timers.IsTimerActive(Timer); });
	FTimerHandle& Timer = DelayTimers.AddDefaulted_GetRef();
	Timers.SetTimer(Timer, FTimerDelegate::CreateUObject(this, &UCrewVoicesSubsystem::FireTrigger, TriggerIndex, Request, Now), Trigger.DelaySeconds, false);
}

void UCrewVoicesSubsystem::FireTrigger(int32 TriggerIndex, FCrewVoiceRequest Request, double AskedAt)
{
	if (!Book || !Book->Triggers.IsValidIndex(TriggerIndex))
	{
		return;
	}
	const FCrewVoiceTrigger& Trigger = Book->Triggers[TriggerIndex];
	if (Trigger.Place != ECrewVoicePlace::Unknown && Place != ECrewVoicePlace::Unknown && Place != Trigger.Place)
	{
		return;
	}
	if (const double* Last = SituationAt.Find(Trigger.Situation))
	{
		// Talked about since the event, or too recently.
		if (*Last >= AskedAt || FPlatformTime::Seconds() - *Last < Trigger.CooldownSeconds)
		{
			return;
		}
	}
	if (MayTalk(Trigger.Priority))
	{
		React(Request);
	}
}

bool UCrewVoicesSubsystem::MayTalk(int32 Priority) const
{
	if (!Book || Priority >= Book->ChatterBelow)
	{
		return Book != nullptr;
	}
	const double Now = FPlatformTime::Seconds();
	return Now >= HushUntil && Now - LastTalkAt >= Book->ChatterGapSeconds;
}

bool UCrewVoicesSubsystem::React(const FCrewVoiceRequest& Request)
{
	TArray<FCrewSpokenLine> Lines;
	if (!Choose(Request, Lines))
	{
		return false;
	}
	const double Now = FPlatformTime::Seconds();
	SituationAt.Add(Request.Situation, Now);
	LastTalkAt = Now;
	LastSpeaker = Lines[0].Speaker;
	ScheduleSilence();
	for (const FCrewSpokenLine& Line : Lines)
	{
		UE_LOG(LogCrewVoices, Log, TEXT("[%s] %s: %s"), *Request.Situation.ToString(), *Line.Speaker.ToString(), *Line.Text.ToString());
	}
	OnTalk.Broadcast(Lines);
	return true;
}

bool UCrewVoicesSubsystem::FindLine(FCrewVoiceRequest Request, FCrewSpokenLine& OutLine)
{
	Request.bSingleLine = true;
	TArray<FCrewSpokenLine> Lines;
	if (!Choose(Request, Lines))
	{
		return false;
	}
	OutLine = Lines[0];
	return true;
}

void UCrewVoicesSubsystem::NoteRadio(bool bTalking)
{
	RadioTalkingSince = bTalking ? FPlatformTime::Seconds() : 0.0;
	ScheduleSilence();
}

void UCrewVoicesSubsystem::ScheduleSilence()
{
	if (Book)
	{
		SilenceLeft = static_cast<float>(FMath::FRandRange(Book->IdleSeconds.X, FMath::Max(Book->IdleSeconds.X, Book->IdleSeconds.Y)));
	}
}

void UCrewVoicesSubsystem::TickIdle()
{
	// Only when it is certain that the player is out there.
	const bool bTalking = RadioTalkingSince > 0.0 && FPlatformTime::Seconds() - RadioTalkingSince < CrewVoicesPrivate::LongestMessageSeconds;
	if (!Book || Place != ECrewVoicePlace::Away || bTalking || !MayTalk(0))
	{
		return;
	}
	SilenceLeft -= CrewVoicesPrivate::IdleTickSeconds;
	if (SilenceLeft > 0.f)
	{
		return;
	}
	ScheduleSilence();
	FCrewVoiceRequest Request;
	Request.Situation = Book->IdleSituation;
	Request.About = Topic;
	Request.Priority = 10;
	React(Request);
}

// --- Choosing -----------------------------------------------------------------------------------

bool UCrewVoicesSubsystem::Choose(const FCrewVoiceRequest& Request, TArray<FCrewSpokenLine>& OutLines)
{
	OutLines.Reset();
	if (!Book || Request.Situation.IsNone())
	{
		return false;
	}

	TMap<FName, FText> Words = Request.Words;
	if (!Request.Subject.IsNone())
	{
		Words.Add(CrewVoiceSpeakers::Subject, GetShortName(Request.Subject));
	}
	if (!ListenerId.IsNone())
	{
		Words.Add(CrewVoiceSpeakers::Listener, GetShortName(ListenerId));
	}

	struct FCandidate
	{
		const FCrewVoiceEntry* Entry = nullptr;
		TArray<FName> Speakers;
		float Score = 0.f;
	};
	TArray<FCandidate> Candidates;
	float Total = 0.f;

	const TArray<FCrewVoiceMember> Cast = GetCast();
	const double Now = GetNowSeconds();
	for (const FCrewVoiceEntry& Entry : Book->Entries)
	{
		if (Entry.Situation != Request.Situation || Entry.Lines.Num() == 0 || (Request.bSingleLine && Entry.Lines.Num() > 1) || Entry.Weight <= 0.f)
		{
			continue;
		}
		if (!Request.About.HasAll(Entry.About) || (!Entry.Subject.IsNone() && Entry.Subject != Request.Subject))
		{
			continue;
		}
		if ((Entry.Listener != ECrewVoiceListener::Anyone && (Entry.Listener == ECrewVoiceListener::Starter) != bListenerIsStarter)
			|| (!Entry.ListenerId.IsNone() && Entry.ListenerId != ListenerId))
		{
			continue;
		}
		if (Entry.FromTime > 1 && GetTimesAbout(Entry.Situation, Request.About) < Entry.FromTime)
		{
			continue;
		}
		const double* SaidAt = Data.SaidAt.Find(Entry.Id);
		if (SaidAt && (Entry.bOnce || FMath::Abs(Now - *SaidAt) < Book->RepeatSeconds))
		{
			continue;
		}
		const bool bWordsKnown = !Entry.Lines.ContainsByPredicate([this, &Words](const FCrewVoiceLine& Line)
		{
			FText Unused;
			return !FillWords(Line.Text, Words, Unused);
		});
		FCandidate Candidate;
		if (!bWordsKnown || !CastEntry(Entry, Request, Cast, Candidate.Speakers))
		{
			continue;
		}
		Candidate.Entry = &Entry;
		Candidate.Score = Entry.Weight * (SaidAt ? 1.f : CrewVoicesPrivate::NeverSaidBoost);
		const int32 Precise = (Entry.About.IsEmpty() ? 0 : 1) + (Entry.Subject.IsNone() ? 0 : 1) + (Entry.ListenerId.IsNone() ? 0 : 1) + (Entry.FromTime > 1 ? 1 : 0);
		Candidate.Score *= FMath::Pow(CrewVoicesPrivate::PreciseBoost, static_cast<float>(Precise));
		if (Request.Speaker.IsNone() && Candidate.Speakers[0] == LastSpeaker)
		{
			Candidate.Score *= CrewVoicesPrivate::SameSpeakerPenalty;
		}
		Total += Candidate.Score;
		Candidates.Add(MoveTemp(Candidate));
	}
	if (Candidates.Num() == 0)
	{
		return false;
	}

	float Roll = FMath::FRand() * Total;
	int32 Picked = 0;
	while (Picked < Candidates.Num() - 1 && Roll >= Candidates[Picked].Score)
	{
		Roll -= Candidates[Picked].Score;
		++Picked;
	}
	const FCandidate& Choice = Candidates[Picked];

	// Too frightened to answer. Alone out there, one always calls in.
	const FCrewVoiceMember* First = FindMember(Cast, Choice.Speakers[0]);
	if (First && Request.Speaker.IsNone() && Request.Priority < Book->ChatterBelow && First->Stress01 >= Book->MuteStress01 && FMath::FRand() < Book->MuteChance)
	{
		return false;
	}

	for (int32 Index = 0; Index < Choice.Entry->Lines.Num(); ++Index)
	{
		FCrewSpokenLine& Line = OutLines.AddDefaulted_GetRef();
		Line.Speaker = Choice.Speakers[Index];
		Line.SpeakerName = GetShortName(Line.Speaker);
		Line.Voice = Choice.Entry->Lines[Index].Voice;
		Line.Priority = Request.Priority;
		FillWords(Choice.Entry->Lines[Index].Text, Words, Line.Text);
	}
	Data.SaidAt.Add(Choice.Entry->Id, Now);
	return true;
}

bool UCrewVoicesSubsystem::CastEntry(const FCrewVoiceEntry& Entry, const FCrewVoiceRequest& Request, const TArray<FCrewVoiceMember>& Cast, TArray<FName>& OutSpeakers) const
{
	const auto StressFits = [&Entry, &Cast](FName Id)
	{
		const FCrewVoiceMember* Member = FindMember(Cast, Id);
		const float Stress = Member ? Member->Stress01 : CrewVoicesPrivate::DefaultStress;
		return Stress >= Entry.MinStress01 && Stress <= Entry.MaxStress01;
	};

	for (int32 Index = 0; Index < Entry.Lines.Num(); ++Index)
	{
		const FName Wanted = Entry.Lines[Index].Speaker;
		FName Speaker;
		if (Index == 0 && !Request.Speaker.IsNone())
		{
			// They call in from where they are.
			if (Wanted.IsNone() || Wanted == Request.Speaker || (Wanted == CrewVoiceSpeakers::Subject && Request.Speaker == Request.Subject))
			{
				Speaker = Request.Speaker;
			}
		}
		else if (Wanted == CrewVoiceSpeakers::Listener)
		{
			Speaker = bListenerIsStarter ? NAME_None : ListenerId;
		}
		else if (Wanted == CrewVoiceSpeakers::Subject)
		{
			Speaker = Request.Subject != ListenerId && FindMember(Cast, Request.Subject) ? Request.Subject : NAME_None;
		}
		else if (!Wanted.IsNone())
		{
			Speaker = Wanted != Request.Subject && CanTalkFromHome(Wanted) ? Wanted : NAME_None;
		}
		else
		{
			TArray<FName> Free;
			for (const FCrewVoiceMember& Member : Cast)
			{
				const bool bHasOwnLine = Entry.Lines.ContainsByPredicate([&Member](const FCrewVoiceLine& Line) { return Line.Speaker == Member.Id; });
				if (Member.bAtMicrophone && Member.Id != ListenerId && Member.Id != Request.Subject && Member.Id != Request.Speaker && !bHasOwnLine
					&& !OutSpeakers.Contains(Member.Id) && (Index > 0 || StressFits(Member.Id)))
				{
					Free.Add(Member.Id);
				}
			}
			if (Free.Num() > 1 && Index == 0)
			{
				Free.Remove(LastSpeaker);
			}
			Speaker = Free.Num() > 0 ? Free[FMath::RandHelper(Free.Num())] : NAME_None;
		}
		if (Speaker.IsNone() || (Index == 0 && !StressFits(Speaker)))
		{
			return false;
		}
		OutSpeakers.Add(Speaker);
	}
	return true;
}

bool UCrewVoicesSubsystem::FillWords(const FText& Pattern, const TMap<FName, FText>& Words, FText& OutText) const
{
	TArray<FString> Wanted;
	CrewVoicesPrivate::FindWords(Pattern.ToString(), Wanted);
	if (Wanted.Num() == 0)
	{
		OutText = Pattern;
		return true;
	}
	FFormatNamedArguments Args;
	for (const FString& Word : Wanted)
	{
		const FText* Value = Words.Find(FName(*Word));
		if (!Value || Value->IsEmpty())
		{
			return false;
		}
		Args.Add(Word, *Value);
	}
	// A word can open a sentence ("{Subject} is back"): its first letter is then a capital. Not after "...", which hesitates.
	FString Text = FText::Format(Pattern, Args).ToString();
	for (int32 i = 0; i < Text.Len(); ++i)
	{
		const bool bAfterEnd = i >= 2 && Text[i - 1] == TEXT(' ') && (Text[i - 2] == TEXT('.') || Text[i - 2] == TEXT('!') || Text[i - 2] == TEXT('?'));
		if (i == 0 || (bAfterEnd && !(i >= 3 && Text[i - 3] == TEXT('.'))))
		{
			Text[i] = FChar::ToUpper(Text[i]);
		}
	}
	OutText = FText::FromString(Text);
	return true;
}

// --- Asking -------------------------------------------------------------------------------------

TArray<FCrewVoiceMember> UCrewVoicesSubsystem::GetCast() const
{
	if (const ICrewVoicesCast* Provider = CastProvider ? Cast<ICrewVoicesCast>(CastProvider.Get()) : nullptr)
	{
		return Provider->GetCrewCast();
	}
	TArray<FCrewVoiceMember> Everyone;
	if (Book)
	{
		for (const FCrewVoiceCharacter& Character : Book->Characters)
		{
			if (!Character.bAlwaysThere)
			{
				FCrewVoiceMember& Member = Everyone.AddDefaulted_GetRef();
				Member.Id = Character.Id;
				Member.Stress01 = CrewVoicesPrivate::DefaultStress;
			}
		}
	}
	return Everyone;
}

const FCrewVoiceMember* UCrewVoicesSubsystem::FindMember(const TArray<FCrewVoiceMember>& Cast, FName Id)
{
	return Cast.FindByPredicate([Id](const FCrewVoiceMember& Member) { return Member.Id == Id; });
}

bool UCrewVoicesSubsystem::CanTalkFromHome(FName Id) const
{
	const FCrewVoiceCharacter* Character = Book ? Book->FindCharacter(Id) : nullptr;
	if (Character && Character->bAlwaysThere)
	{
		return true;
	}
	if (Id.IsNone() || Id == ListenerId)
	{
		return false;
	}
	const TArray<FCrewVoiceMember> Cast = GetCast();
	const FCrewVoiceMember* Member = FindMember(Cast, Id);
	return Member && Member->bAtMicrophone;
}

FName UCrewVoicesSubsystem::FindStandIn() const
{
	FName Best;
	float BestStress = TNumericLimits<float>::Max();
	for (const FCrewVoiceMember& Member : GetCast())
	{
		if (Member.bAtMicrophone && Member.Id != ListenerId && Member.Stress01 < BestStress)
		{
			Best = Member.Id;
			BestStress = Member.Stress01;
		}
	}
	if (Best.IsNone() && Book)
	{
		const FCrewVoiceCharacter* Computer = Book->Characters.FindByPredicate([](const FCrewVoiceCharacter& C) { return C.bAlwaysThere; });
		Best = Computer ? Computer->Id : NAME_None;
	}
	return Best;
}

bool UCrewVoicesSubsystem::IsCrewCharacter(FName Id) const
{
	const FCrewVoiceCharacter* Character = Book ? Book->FindCharacter(Id) : nullptr;
	return Character && !Character->bAlwaysThere;
}

FText UCrewVoicesSubsystem::GetShortName(FName Id) const
{
	const FCrewVoiceCharacter* Character = Book ? Book->FindCharacter(Id) : nullptr;
	return Character && !Character->ShortName.IsEmpty() ? Character->ShortName : FText::FromName(Id);
}

FName UCrewVoicesSubsystem::TimesKey(FName Situation, const FGameplayTag& Tag)
{
	return Tag.IsValid() ? FName(*FString::Printf(TEXT("%s|%s"), *Situation.ToString(), *Tag.ToString())) : Situation;
}

void UCrewVoicesSubsystem::CountTime(FName Situation, const FGameplayTagContainer& About)
{
	++Data.Times.FindOrAdd(Situation);
	for (const FGameplayTag& Tag : About)
	{
		++Data.Times.FindOrAdd(TimesKey(Situation, Tag));
	}
}

int32 UCrewVoicesSubsystem::GetTimes(FName Situation, FGameplayTag Tag) const
{
	return Data.Times.FindRef(TimesKey(Situation, Tag));
}

int32 UCrewVoicesSubsystem::GetTimesAbout(FName Situation, const FGameplayTagContainer& About) const
{
	if (About.IsEmpty())
	{
		return GetTimes(Situation, FGameplayTag());
	}
	// The rarest of what it is about: the same zone does not make it the same mission.
	int32 Times = MAX_int32;
	for (const FGameplayTag& Tag : About)
	{
		Times = FMath::Min(Times, GetTimes(Situation, Tag));
	}
	return Times;
}

double UCrewVoicesSubsystem::GetNowSeconds() const
{
	const UGameInstance* GI = GetGameInstance();
	const UGameClockSubsystem* Clock = GI ? GI->GetSubsystem<UGameClockSubsystem>() : nullptr;
	return Clock ? Clock->GetGameTimeSeconds() : FPlatformTime::Seconds();
}

// --- Save and debug -----------------------------------------------------------------------------

FInstancedStruct UCrewVoicesSubsystem::CaptureState_Implementation() const
{
	return FInstancedStruct::Make(Data);
}

void UCrewVoicesSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FCrewVoicesSaveData* Saved = InState.GetPtr<FCrewVoicesSaveData>();
	if (!Saved)
	{
		return;
	}
	Data = *Saved;
	if (const UGameInstance* GI = GetGameInstance())
	{
		for (FTimerHandle& Timer : DelayTimers)
		{
			GI->GetTimerManager().ClearTimer(Timer);
		}
	}
	DelayTimers.Reset();
	SituationAt.Reset();
	LastTalkAt = HushUntil = -1000.0;
	RadioTalkingSince = 0.0;
	QuietUntil = FPlatformTime::Seconds() + GetDefault<UCrewVoicesSettings>()->QuietAfterLoadSeconds;
	ScheduleSilence();
}

void UCrewVoicesSubsystem::DumpToLog() const
{
	const double Now = FPlatformTime::Seconds();
	UE_LOG(LogCrewVoices, Display, TEXT("Crew voices: book %s, provider %s, listener %s%s, place %s, topic %s, hush %.0f s, idle in %.0f s, %d entries said."),
		*GetNameSafe(Book), *GetNameSafe(CastProvider), *ListenerId.ToString(), bListenerIsStarter ? TEXT(" (starter)") : TEXT(""),
		Place == ECrewVoicePlace::Away ? TEXT("away") : (Place == ECrewVoicePlace::Home ? TEXT("home") : TEXT("unknown")),
		*Topic.ToStringSimple(), FMath::Max(0.0, HushUntil - Now), SilenceLeft, Data.SaidAt.Num());
	for (const FCrewVoiceMember& Member : GetCast())
	{
		UE_LOG(LogCrewVoices, Display, TEXT("  %s: stress %.2f%s"), *Member.Id.ToString(), Member.Stress01, Member.bAtMicrophone ? TEXT(", at the microphone") : TEXT(""));
	}
	for (const TPair<FName, int32>& Pair : Data.Times)
	{
		if (!Pair.Key.ToString().Contains(TEXT("|")))
		{
			UE_LOG(LogCrewVoices, Display, TEXT("  %s: %d time(s)"), *Pair.Key.ToString(), Pair.Value);
		}
	}
}

static FAutoConsoleCommandWithWorldAndArgs GVoicesStatusCommand(
	TEXT("voices.status"),
	TEXT("Crew voices: who can talk, how stressed, where the player is, how often each situation happened."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (const UCrewVoicesSubsystem* Voices = UCrewVoicesSubsystem::Get(World))
		{
			Voices->DumpToLog();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GVoicesSayCommand(
	TEXT("voices.say"),
	TEXT("voices.say <Situation> [subject id or -] [tag...]: makes the crew react now."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UCrewVoicesSubsystem* Voices = UCrewVoicesSubsystem::Get(World);
		if (!Voices || Args.Num() == 0)
		{
			return;
		}
		FCrewVoiceRequest Request;
		Request.Situation = FName(*Args[0]);
		Request.Priority = 60;
		if (Args.Num() > 1 && Args[1] != TEXT("-"))
		{
			Request.Subject = FName(*Args[1]);
		}
		for (int32 Index = 2; Index < Args.Num(); ++Index)
		{
			const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(*Args[Index]), /*ErrorIfNotFound*/ false);
			if (Tag.IsValid())
			{
				Request.About.AddTag(Tag);
			}
		}
		if (!Voices->React(Request))
		{
			UE_LOG(LogCrewVoices, Display, TEXT("Nobody has anything (new) to say about %s."), *Args[0]);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GVoicesResetCommand(
	TEXT("voices.reset"),
	TEXT("The crew forgets everything it said."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UCrewVoicesSubsystem* Voices = UCrewVoicesSubsystem::Get(World))
		{
			Voices->RestoreState_Implementation(FInstancedStruct::Make(FCrewVoicesSaveData()));
		}
	}));
