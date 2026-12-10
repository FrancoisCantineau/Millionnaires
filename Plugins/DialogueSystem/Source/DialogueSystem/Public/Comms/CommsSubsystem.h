#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "CommsSubsystem.generated.h"

class UAudioComponent;
class UDialogueSpeaker;
class USoundBase;

/** One radio / intercom message: a crew member calling, the ship AI, an announcement. */
USTRUCT(BlueprintType)
struct DIALOGUESYSTEM_API FCommsMessage
{
	GENERATED_BODY()

	/** Who talks (name, portrait, colour). Empty = unattributed (ship announcement). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comms")
	TObjectPtr<UDialogueSpeaker> Speaker;

	/** Subtitle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comms", meta = (MultiLine = true))
	FText Text;

	/** Voice line (played in 2D, like a radio in the ear). Its length drives the duration. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comms")
	TObjectPtr<USoundBase> Voice;

	/** Duration when there is no voice. 0 = estimated from the text length. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comms", meta = (ClampMin = "0.0", Units = "s"))
	float Duration = 0.f;

	/** Higher plays first. Suggested: 0 chatter, 50 mission, 100 alarm / ship AI. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comms")
	int32 Priority = 50;

	/** Cut the current message if it has a lower priority. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comms")
	bool bInterruptLower = false;

	/** Dropped if still waiting after this long (an old "where are you?" is pointless). 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comms", meta = (ClampMin = "0.0", Units = "s"))
	float MaxWaitSeconds = 20.f;

	/** Channel for UI and filters (Comms.Crew, Comms.ShipAI, Comms.Announcement). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comms")
	FGameplayTag Channel;

	/** Optional id: a message with the same id already queued or playing is not queued again. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comms")
	FName MessageId;
};

/** A waiting message (kept as a UPROPERTY so its speaker and voice stay loaded). */
USTRUCT()
struct FCommsQueuedMessage
{
	GENERATED_BODY()

	UPROPERTY()
	FCommsMessage Message;

	double QueuedAt = 0.0;
	int64 Order = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCommsMessage, const FCommsMessage&, Message, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCommsMessageEnded, const FCommsMessage&, Message, bool, bInterrupted);

/**
 * The radio: one message at a time, by priority, so crew calls, mission voice lines and ship
 * announcements never talk over each other. The HUD shows subtitles from OnMessageStarted /
 * OnMessageEnded; the event bus gets Event.Comms.Started / Ended (Name = MessageId).
 */
UCLASS()
class DIALOGUESYSTEM_API UCommsSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UCommsSubsystem* Get(const UObject* WorldContext);

	/** Queues a message. Returns false if a message with the same MessageId is already queued or playing. */
	UFUNCTION(BlueprintCallable, Category = "Comms")
	bool QueueMessage(const FCommsMessage& Message);

	/** Shortcut: speaker + text + optional voice. */
	UFUNCTION(BlueprintCallable, Category = "Comms", meta = (AdvancedDisplay = "Priority"))
	bool Say(UDialogueSpeaker* Speaker, FText Text, USoundBase* Voice = nullptr, int32 Priority = 50);

	/** Stops the current message and plays the next one. */
	UFUNCTION(BlueprintCallable, Category = "Comms")
	void SkipCurrent();

	/** Empties the queue (and stops the current message if bIncludeCurrent). */
	UFUNCTION(BlueprintCallable, Category = "Comms")
	void ClearQueue(bool bIncludeCurrent = false);

	UFUNCTION(BlueprintPure, Category = "Comms")
	bool IsPlaying() const { return bPlaying; }

	UFUNCTION(BlueprintPure, Category = "Comms")
	FCommsMessage GetCurrentMessage() const { return Current; }

	UFUNCTION(BlueprintPure, Category = "Comms")
	int32 GetQueueLength() const { return Queue.Num(); }

	/** Played messages, oldest first (radio log). */
	UFUNCTION(BlueprintPure, Category = "Comms")
	const TArray<FCommsMessage>& GetHistory() const { return History; }

	/** Silence between two messages. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comms")
	float GapSeconds = 0.4f;

	UPROPERTY(BlueprintAssignable, Category = "Comms")
	FOnCommsMessage OnMessageStarted;

	UPROPERTY(BlueprintAssignable, Category = "Comms")
	FOnCommsMessageEnded OnMessageEnded;

protected:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;

private:
	void PlayNext();
	void EndCurrent(bool bInterrupted);
	float ComputeDuration(const FCommsMessage& Message) const;
	void Publish(bool bStarted, const FCommsMessage& Message) const;
	double Now() const;

	UPROPERTY()
	TArray<FCommsQueuedMessage> Queue;

	UPROPERTY()
	FCommsMessage Current;
	bool bPlaying = false;
	int64 NextOrder = 0;

	UPROPERTY()
	TObjectPtr<UAudioComponent> VoiceComponent;

	UPROPERTY()
	TArray<FCommsMessage> History;

	FTimerHandle EndTimer;
	FTimerHandle GapTimer;
};
