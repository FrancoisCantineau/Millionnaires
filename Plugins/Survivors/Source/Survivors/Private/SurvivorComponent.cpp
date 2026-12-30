#include "SurvivorComponent.h"

#include "Components/AudioComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "LockableInterface.h"
#include "SurvivorDefinition.h"
#include "SurvivorsLog.h"
#include "SurvivorsSubsystem.h"
#include "SurvivorsTags.h"
#include "Text/GameTextSettings.h"
#include "Sound/SoundBase.h"

#define LOCTEXT_NAMESPACE "Survivor"

USurvivorComponent::USurvivorComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

// ---------------------------------------------------------------------------------------------
// Lifetime and save
// ---------------------------------------------------------------------------------------------

void USurvivorComponent::BeginPlay()
{
	Super::BeginPlay();
	if (SurvivorId.IsNone())
	{
		UE_LOG(LogSurvivors, Warning, TEXT("%s: survivor without SurvivorId (not saved)."), *GetNameSafe(GetOwner()));
	}
	ApplySavedState();
	if (USurvivorsSubsystem* Survivors = USurvivorsSubsystem::Get(this))
	{
		Survivors->RegisterSurvivor(this);
	}
}

void USurvivorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnwatchEvents();
	if (USurvivorsSubsystem* Survivors = USurvivorsSubsystem::Get(this))
	{
		Survivors->UnregisterSurvivor(this);
	}
	Super::EndPlay(EndPlayReason);
}

void USurvivorComponent::ApplySavedState()
{
	const USurvivorsSubsystem* Survivors = USurvivorsSubsystem::Get(this);
	const FSurvivorSaveEntry* Entry = Survivors ? Survivors->FindEntry(SurvivorId) : nullptr;
	if (Entry)
	{
		LoadFrom(*Entry);
	}
	else
	{
		LoadFrom(FSurvivorSaveEntry());
		Trust = Definition ? Definition->StartingTrust : 0.f;
	}
	ApplyPresence();
	SetDoorLocked(!bDoorOpened || State == ESurvivorState::Hostile || State == ESurvivorState::Detained);
	WatchEvents();
}

void USurvivorComponent::LoadFrom(const FSurvivorSaveEntry& Entry)
{
	State = Entry.State;
	Trust = Entry.Trust;
	bMet = Entry.bMet;
	bDoorOpened = Entry.bDoorOpened;
	Offered = Entry.Offered;
	Completed = Entry.Completed;
	EventsSeen = Entry.EventsSeen;
}

void USurvivorComponent::Save() const
{
	USurvivorsSubsystem* Survivors = USurvivorsSubsystem::Get(this);
	if (!Survivors)
	{
		return;
	}
	FSurvivorSaveEntry Entry;
	Entry.State = State;
	Entry.Trust = Trust;
	Entry.bMet = bMet;
	Entry.bDoorOpened = bDoorOpened;
	Entry.Offered = Offered;
	Entry.Completed = Completed;
	Entry.EventsSeen = EventsSeen;
	Survivors->WriteEntry(SurvivorId, Entry);
}

// ---------------------------------------------------------------------------------------------
// Talking
// ---------------------------------------------------------------------------------------------

void USurvivorComponent::Talk(AActor* Player, AActor* Via)
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (bAway || State == ESurvivorState::Gone || State == ESurvivorState::Dead)
	{
		Publish(SurvivorsTags::Event_Survivor_NoAnswer, Player);
		const FText NoAnswer = GameText::Get(TEXT("Survivors.NoAnswer"), LOCTEXT("NoAnswer", "(No answer.)"));
		if (const USurvivorsSubsystem* Survivors = USurvivorsSubsystem::Get(this); Survivors && Survivors->OnAnyLineSpoken.IsBound())
		{
			Survivors->OnAnyLineSpoken.Broadcast(FText::GetEmpty(), NoAnswer, nullptr, Via ? Via : GetOwner());
		}
		else if (bDebugSubtitles && GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Silver, NoAnswer.ToString());
		}
		return;
	}
	// Spamming the button does not skip lines.
	if (World->GetTimeSeconds() - LastTalkTime < 1.5)
	{
		return;
	}
	LastTalkTime = World->GetTimeSeconds();
	Publish(SurvivorsTags::Event_Survivor_Answered, Player);
	if (!Definition)
	{
		UE_LOG(LogSurvivors, Warning, TEXT("%s: survivor without a Definition."), *GetNameSafe(GetOwner()));
		return;
	}

	if (State == ESurvivorState::Hostile)
	{
		SpeakRandom(Definition->HostileLines, Via);
		return;
	}
	if (State == ESurvivorState::Detained)
	{
		SpeakRandom(Definition->DetainedLines, Via);
		return;
	}
	if (!bMet)
	{
		bMet = true;
		SpeakRandom(Definition->GreetingLines, Via);
		Publish(SurvivorsTags::Event_Survivor_Met, Player);
		Save();
		if (Definition->GreetingLines.Num() > 0)
		{
			return; // the offer comes the next time
		}
	}

	const FSurvivorDeal* Deal = FindCurrentDeal();
	if (!Deal)
	{
		if (Definition->bOpensWhenTrusted && !bDoorOpened && Trust >= Definition->TrustToOpen)
		{
			SpeakRandom(Definition->OpenDoorLines, Via);
			OpenHideout(Player);
		}
		else
		{
			SpeakRandom(Definition->IdleLines, Via);
		}
		return;
	}
	if (!Offered.Contains(Deal->DealId))
	{
		Offered.Add(Deal->DealId);
		Speak(Deal->OfferLine, Via);
		Publish(SurvivorsTags::Event_Survivor_DealOffered, Player, FGameplayTagContainer(), static_cast<float>(Definition->Deals.IndexOfByPredicate([Deal](const FSurvivorDeal& Each) { return &Each == Deal; })));
		Save();
		return; // handed over (or asked again) the next time the player talks
	}
	else if (Deal->Condition && !Deal->Condition->IsMet(this, Player))
	{
		Speak(Deal->Condition->UnmetLine.IsEmpty() ? Deal->OfferLine : Deal->Condition->UnmetLine, Via);
		return;
	}
	CompleteDeal(*Deal, Player, Via);
}

const FSurvivorDeal* USurvivorComponent::FindCurrentDeal() const
{
	if (!Definition)
	{
		return nullptr;
	}
	// First what the player's discoveries bring up.
	const USurvivorsSubsystem* Survivors = USurvivorsSubsystem::Get(this);
	for (const FSurvivorDeal& Deal : Definition->Deals)
	{
		if (Deal.OnceKnown.IsValid() && Survivors && Survivors->IsKnown(Deal.OnceKnown) && !Survivors->IsKnown(Deal.UntilKnown)
			&& Trust >= Deal.MinTrust && !Completed.Contains(Deal.DealId))
		{
			return &Deal;
		}
	}
	for (const FSurvivorDeal& Deal : Definition->Deals)
	{
		if (Deal.OnceKnown.IsValid() || Completed.Contains(Deal.DealId) || (Survivors && Survivors->IsKnown(Deal.UntilKnown)))
		{
			continue;
		}
		// Deals come in order: the first one not done is the current one, once trusted enough.
		return Trust >= Deal.MinTrust ? &Deal : nullptr;
	}
	return nullptr;
}

bool USurvivorComponent::GetCurrentDeal(FSurvivorDeal& OutDeal) const
{
	if (const FSurvivorDeal* Deal = FindCurrentDeal())
	{
		OutDeal = *Deal;
		return true;
	}
	return false;
}

float USurvivorComponent::GetLieChance() const
{
	// An honest survivor never lies. A dishonest one lies less to someone it trusts.
	const float Honesty = Definition ? Definition->Honesty : 1.f;
	return FMath::Clamp((1.f - Honesty) * FMath::Lerp(1.f, 0.4f, FMath::Clamp(Trust / 100.f, 0.f, 1.f)), 0.f, 1.f);
}

void USurvivorComponent::CompleteDeal(const FSurvivorDeal& Deal, AActor* Player, AActor* Via)
{
	// Copy: rewards may change the state (leave, open...) but never the deals array.
	const FName DealId = Deal.DealId;
	if (Deal.Condition)
	{
		Deal.Condition->Fulfil(this, Player);
	}
	const bool bBroken = Deal.bCanBreakPromise && FMath::FRand() < GetLieChance();
	Completed.AddUnique(DealId);
	AddTrust(Deal.TrustGain);

	const FSurvivorLine& Line = (bBroken && !Deal.BrokenLine.IsEmpty()) ? Deal.BrokenLine : Deal.DoneLine;
	Speak(Line, Via);
	for (USurvivorReward* Reward : (bBroken ? Deal.BrokenRewards : Deal.Rewards))
	{
		if (Reward)
		{
			Reward->Grant(this, Player);
		}
	}

	FGameplayTagContainer Tags;
	Tags.AddTag(bBroken ? SurvivorsTags::Survivor_Promise_Broken : SurvivorsTags::Survivor_Promise_Kept);
	Publish(SurvivorsTags::Event_Survivor_DealDone, Player, Tags);
	UE_LOG(LogSurvivors, Log, TEXT("%s: deal %s done (%s)."), *SurvivorId.ToString(), *DealId.ToString(), bBroken ? TEXT("promise broken") : TEXT("kept"));
	OnDealDone.Broadcast(DealId, !bBroken);
	Save();
}

void USurvivorComponent::Speak(const FSurvivorLine& Line, AActor* Via)
{
	AActor* Owner = GetOwner();
	if (!Owner || Line.IsEmpty())
	{
		return;
	}
	if (Line.Voice)
	{
		if (VoiceAudio)
		{
			VoiceAudio->Stop();
		}
		VoiceAudio = Via ? UGameplayStatics::SpawnSoundAttached(Line.Voice, Via->GetRootComponent())
			: UGameplayStatics::SpawnSoundAttached(Line.Voice, Owner->GetRootComponent());
	}
	OnLineSpoken.Broadcast(Line.Subtitle, Line.Voice);
	if (const USurvivorsSubsystem* Survivors = USurvivorsSubsystem::Get(this); Survivors && Survivors->OnAnyLineSpoken.IsBound())
	{
		Survivors->OnAnyLineSpoken.Broadcast(GetDisplayName(), Line.Subtitle, Line.Voice, Via ? Via : Owner);
	}
	else if (bDebugSubtitles && GEngine && !Line.Subtitle.IsEmpty())
	{
		const FText Name = GetDisplayName();
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::White, FString::Printf(TEXT("%s : %s"), *Name.ToString(), *Line.Subtitle.ToString()));
	}
}

void USurvivorComponent::SpeakRandom(const TArray<FSurvivorLine>& Lines, AActor* Via)
{
	if (Lines.Num() > 0)
	{
		Speak(Lines[FMath::RandRange(0, Lines.Num() - 1)], Via);
	}
}

// ---------------------------------------------------------------------------------------------
// Trust and state
// ---------------------------------------------------------------------------------------------

void USurvivorComponent::AddTrust(float Delta)
{
	Trust = FMath::Clamp(Trust + Delta, 0.f, 100.f);
	Save();
}

void USurvivorComponent::SetState(ESurvivorState NewState)
{
	if (State == NewState)
	{
		return;
	}
	State = NewState;
	ApplyPresence();
	Publish(SurvivorsTags::Event_Survivor_StateChanged, nullptr, FGameplayTagContainer(), static_cast<float>(State));
	OnStateChanged.Broadcast(State);
	Save();
}

void USurvivorComponent::SetAway(bool bInAway)
{
	if (bAway != bInAway)
	{
		bAway = bInAway;
		ApplyPresence();
	}
}

void USurvivorComponent::ApplyPresence()
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}
	const bool bHidden = bAway || State == ESurvivorState::Gone;
	Owner->SetActorHiddenInGame(bHidden);
	Owner->SetActorEnableCollision(!bHidden);
}

void USurvivorComponent::SetDoorLocked(bool bLocked)
{
	if (AActor* Door = HideoutDoor.Get())
	{
		ILockableInterface::SetObjectLocked(Door, bLocked, GetOwner());
	}
}

void USurvivorComponent::OpenHideout(AActor* Player)
{
	if (bDoorOpened || State == ESurvivorState::Dead || State == ESurvivorState::Gone)
	{
		return;
	}
	bDoorOpened = true;
	SetDoorLocked(false);
	Publish(SurvivorsTags::Event_Survivor_DoorOpened, Player);
	if (State == ESurvivorState::Barricaded)
	{
		SetState(ESurvivorState::Open);
	}
	Save();
}

void USurvivorComponent::MakeHostile()
{
	if (State == ESurvivorState::Dead || State == ESurvivorState::Gone || State == ESurvivorState::Detained)
	{
		return;
	}
	SetDoorLocked(true);
	SetState(ESurvivorState::Hostile);
}

void USurvivorComponent::Detain()
{
	if (State == ESurvivorState::Dead || State == ESurvivorState::Gone)
	{
		return;
	}
	SetDoorLocked(true);
	SetState(ESurvivorState::Detained);
}

void USurvivorComponent::Leave()
{
	if (State != ESurvivorState::Dead)
	{
		SetState(ESurvivorState::Gone);
	}
}

void USurvivorComponent::Kill()
{
	SetState(ESurvivorState::Dead);
}

// ---------------------------------------------------------------------------------------------
// Awaited events
// ---------------------------------------------------------------------------------------------

bool USurvivorComponent::HasSeenEventFor(const USurvivorDealCondition* Condition) const
{
	if (!Definition)
	{
		return false;
	}
	for (const FSurvivorDeal& Deal : Definition->Deals)
	{
		if (Deal.Condition == Condition)
		{
			return EventsSeen.Contains(Deal.DealId);
		}
	}
	return false;
}

void USurvivorComponent::WatchEvents()
{
	UnwatchEvents();
	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	if (!Bus || !Definition)
	{
		return;
	}
	for (const FSurvivorDeal& Deal : Definition->Deals)
	{
		const FGameplayTag EventTag = Deal.Condition ? Deal.Condition->GetWatchedEvent() : FGameplayTag();
		if (!EventTag.IsValid() || Completed.Contains(Deal.DealId) || EventHandles.Contains(EventTag))
		{
			continue;
		}
		EventHandles.Add(EventTag, Bus->SubscribeNative(EventTag, this, [this](const FEventContext& Context)
		{
			HandleWatchedEvent(Context);
		}));
	}
}

void USurvivorComponent::UnwatchEvents()
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : EventHandles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	EventHandles.Reset();
}

void USurvivorComponent::HandleWatchedEvent(const FEventContext& Context)
{
	if (!Definition)
	{
		return;
	}
	for (const FSurvivorDeal& Deal : Definition->Deals)
	{
		const USurvivorDealCondition* Condition = Deal.Condition;
		if (!Condition || Condition->GetWatchedEvent() != Context.EventTag || Completed.Contains(Deal.DealId) || EventsSeen.Contains(Deal.DealId))
		{
			continue;
		}
		if (Condition->MustHappenAfterOffer() && !Offered.Contains(Deal.DealId))
		{
			continue;
		}
		if (!Condition->MatchesEvent(Context))
		{
			continue;
		}
		EventsSeen.Add(Deal.DealId);
		Save();
		if (const FSurvivorLine* Line = Condition->GetHappenedLine())
		{
			Speak(*Line, nullptr);
			// Relayed by the ship's speakers (looked up by name: harmless without a listener).
			const FGameplayTag Intercom = FGameplayTag::RequestGameplayTag(TEXT("Event.Intercom.Broadcast"), /*ErrorIfNotFound*/ false);
			UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
			if (Intercom.IsValid() && Bus && Line->Voice)
			{
				FEventContext Broadcast = FEventContext::Make(Intercom, GetOwner());
				Broadcast.Payload = Line->Voice;
				Bus->Broadcast(Intercom, Broadcast);
			}
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Bus, interaction
// ---------------------------------------------------------------------------------------------

void USurvivorComponent::Publish(const FGameplayTag& EventTag, AActor* Player, const FGameplayTagContainer& Tags, float Magnitude) const
{
	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	if (!Bus)
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, GetOwner(), Player);
	Context.AdditionalTags = Tags;
	Context.Magnitude = Magnitude;
	Context.Name = SurvivorId;
	Bus->Broadcast(EventTag, Context);
}

void USurvivorComponent::Interact_Implementation(AActor* Interactor)
{
	Talk(Interactor, nullptr);
}

FText USurvivorComponent::GetInteractionDisplayName_Implementation() const
{
	if (State == ESurvivorState::Dead || State == ESurvivorState::Gone || bAway)
	{
		return FText::GetEmpty();
	}
	return GetTalkPrompt(/*bThroughDoor*/ false);
}

FText USurvivorComponent::GetDisplayName() const
{
	return (Definition && !Definition->DisplayName.IsEmpty()) ? Definition->DisplayName : FText::FromName(SurvivorId);
}

FText USurvivorComponent::GetTalkPrompt(bool bThroughDoor) const
{
	const FText Name = GetDisplayName();
	if (!bMet)
	{
		return bThroughDoor ? GameText::Get(TEXT("Survivors.Prompt.Knock"), LOCTEXT("Knock", "Knock"))
			: FText::Format(GameText::Get(TEXT("Survivors.Prompt.Talk"), LOCTEXT("Talk", "Talk to {0}")), Name);
	}
	FSurvivorDeal Deal;
	if (GetCurrentDeal(Deal) && Offered.Contains(Deal.DealId) && !Deal.Summary.IsEmpty())
	{
		return FText::Format(GameText::Get(TEXT("Survivors.Prompt.Deal"), LOCTEXT("Deal", "{0}: {1}")), Name, Deal.Summary);
	}
	return FText::Format(GameText::Get(TEXT("Survivors.Prompt.Talk"), LOCTEXT("Talk", "Talk to {0}")), Name);
}

#undef LOCTEXT_NAMESPACE
