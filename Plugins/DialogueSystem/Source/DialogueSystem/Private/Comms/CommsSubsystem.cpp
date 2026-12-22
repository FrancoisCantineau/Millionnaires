#include "Comms/CommsSubsystem.h"

#include "Components/AudioComponent.h"
#include "DialogueSystemLog.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "Kismet/GameplayStatics.h"
#include "NativeGameplayTags.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Comms_Started, "Event.Comms.Started", "A radio message started (Name = MessageId, AdditionalTags = channel).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Comms_Ended, "Event.Comms.Ended", "A radio message ended (Name = MessageId, AdditionalTags = channel).");

namespace CommsPrivate
{
	constexpr int32 MaxHistory = 50;
	/** Reading speed for messages without a voice. */
	constexpr float CharactersPerSecond = 15.f;
}

UCommsSubsystem* UCommsSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UCommsSubsystem>() : nullptr;
}

bool UCommsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UCommsSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(EndTimer);
		World->GetTimerManager().ClearTimer(GapTimer);
	}
	if (VoiceComponent)
	{
		VoiceComponent->Stop();
		VoiceComponent = nullptr;
	}
	Queue.Reset();
	Super::Deinitialize();
}

double UCommsSubsystem::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

bool UCommsSubsystem::QueueMessage(const FCommsMessage& Message)
{
	if (!Message.MessageId.IsNone())
	{
		if ((bPlaying && Current.MessageId == Message.MessageId)
			|| Queue.ContainsByPredicate([&Message](const FCommsQueuedMessage& Q) { return Q.Message.MessageId == Message.MessageId; }))
		{
			return false;
		}
	}

	FCommsQueuedMessage Entry;
	Entry.Message = Message;
	Entry.QueuedAt = Now();
	Entry.Order = NextOrder++;
	Queue.Add(Entry);

	if (bPlaying && Message.bInterruptLower && Message.Priority > Current.Priority)
	{
		EndCurrent(true); // plays the next one, which is this one or better
		return true;
	}
	const UWorld* World = GetWorld();
	if (!bPlaying && World && !World->GetTimerManager().IsTimerActive(GapTimer))
	{
		PlayNext();
	}
	return true;
}

bool UCommsSubsystem::Say(UDialogueSpeaker* Speaker, FText Text, USoundBase* Voice, int32 Priority)
{
	FCommsMessage Message;
	Message.Speaker = Speaker;
	Message.Text = Text;
	Message.Voice = Voice;
	Message.Priority = Priority;
	return QueueMessage(Message);
}

void UCommsSubsystem::SkipCurrent()
{
	if (bPlaying)
	{
		EndCurrent(true);
	}
}

void UCommsSubsystem::ClearQueue(bool bIncludeCurrent)
{
	Queue.Reset();
	if (bIncludeCurrent && bPlaying)
	{
		EndCurrent(true);
	}
}

float UCommsSubsystem::ComputeDuration(const FCommsMessage& Message) const
{
	// A looping sound reports a duration of 10000 s: treated as unknown.
	if (Message.Voice && Message.Voice->GetDuration() > 0.f && Message.Voice->GetDuration() < 1000.f)
	{
		return Message.Voice->GetDuration();
	}
	if (Message.Duration > 0.f)
	{
		return Message.Duration;
	}
	return FMath::Clamp(Message.Text.ToString().Len() / CommsPrivate::CharactersPerSecond, 2.f, 10.f);
}

void UCommsSubsystem::PlayNext()
{
	UWorld* World = GetWorld();
	if (!World || bPlaying)
	{
		return;
	}

	// Forget stale messages, then take the highest priority (oldest first on ties).
	const double Time = Now();
	Queue.RemoveAll([Time](const FCommsQueuedMessage& Q) { return Q.Message.MaxWaitSeconds > 0.f && Time - Q.QueuedAt > Q.Message.MaxWaitSeconds; });
	if (Queue.IsEmpty())
	{
		return;
	}
	int32 BestIndex = 0;
	for (int32 Index = 1; Index < Queue.Num(); ++Index)
	{
		const FCommsQueuedMessage& A = Queue[Index];
		const FCommsQueuedMessage& B = Queue[BestIndex];
		if (A.Message.Priority > B.Message.Priority || (A.Message.Priority == B.Message.Priority && A.Order < B.Order))
		{
			BestIndex = Index;
		}
	}
	Current = Queue[BestIndex].Message;
	Queue.RemoveAt(BestIndex);
	bPlaying = true;

	if (Current.Voice)
	{
		VoiceComponent = UGameplayStatics::SpawnSound2D(World, Current.Voice, 1.f, 1.f, 0.f, nullptr, false, true);
	}
	const float Duration = ComputeDuration(Current);
	World->GetTimerManager().SetTimer(EndTimer, FTimerDelegate::CreateUObject(this, &UCommsSubsystem::EndCurrent, false), Duration, false);

	UE_LOG(LogDialogue, Log, TEXT("[Comms] %s (priority %d, %.1fs)"), *Current.Text.ToString(), Current.Priority, Duration);
	OnMessageStarted.Broadcast(Current, Duration);
	Publish(true, Current);
}

void UCommsSubsystem::EndCurrent(bool bInterrupted)
{
	UWorld* World = GetWorld();
	if (!bPlaying)
	{
		return;
	}
	if (World)
	{
		World->GetTimerManager().ClearTimer(EndTimer);
	}
	if (VoiceComponent)
	{
		VoiceComponent->Stop();
		VoiceComponent = nullptr;
	}
	bPlaying = false;
	const FCommsMessage Ended = Current;
	History.Add(Ended);
	if (History.Num() > CommsPrivate::MaxHistory)
	{
		History.RemoveAt(0);
	}
	OnMessageEnded.Broadcast(Ended, bInterrupted);
	Publish(false, Ended);

	if (!World)
	{
		return;
	}
	if (bInterrupted || GapSeconds <= 0.f)
	{
		PlayNext();
	}
	else
	{
		World->GetTimerManager().SetTimer(GapTimer, FTimerDelegate::CreateUObject(this, &UCommsSubsystem::PlayNext), GapSeconds, false);
	}
}

void UCommsSubsystem::Publish(bool bStarted, const FCommsMessage& Message) const
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		FGameplayTagContainer Tags;
		if (Message.Channel.IsValid())
		{
			Tags.AddTag(Message.Channel);
		}
		Bus->PublishEventWithDetails(bStarted ? FGameplayTag(TAG_Event_Comms_Started) : FGameplayTag(TAG_Event_Comms_Ended), nullptr, Tags,
			static_cast<float>(Message.Priority), Message.MessageId);
	}
}
