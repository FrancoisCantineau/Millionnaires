#include "GameplayAction_QueueComms.h"

#include "Actions/GameplayActionRuntime.h"
#include "Core/GameplayEventContext.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace QueueCommsPrivate
{
	static UCommsSubsystem* FindComms(const FEventContext& Context)
	{
		const AActor* Source = Context.Sender.IsValid() ? Context.Sender.Get() : Context.Instigator.Get();
		return Source ? UCommsSubsystem::Get(Source) : nullptr;
	}
}

EGameplayActionExecutionType UGameplayAction_QueueComms::GetExecutionType_Implementation()
{
	return bWaitUntilPlayed ? EGameplayActionExecutionType::Latent : EGameplayActionExecutionType::Instant;
}

void UGameplayAction_QueueComms::Execute_Implementation(const FEventContext& Context)
{
	if (UCommsSubsystem* Comms = QueueCommsPrivate::FindComms(Context))
	{
		Comms->QueueMessage(Message);
	}
}

void UGameplayAction_QueueComms::ExecuteLatent_Implementation(UGameplayActionRuntime* ActionRuntime, const FEventContext& Context)
{
	UCommsSubsystem* Comms = QueueCommsPrivate::FindComms(Context);
	FCommsMessage ToQueue = Message;
	if (ToQueue.MessageId.IsNone())
	{
		// An id lets us recognise the end of this very message.
		ToQueue.MessageId = MakeUniqueObjectName(this, UObject::StaticClass(), TEXT("Comms"));
	}
	if (!Comms || !Comms->QueueMessage(ToQueue))
	{
		if (ActionRuntime)
		{
			ActionRuntime->NotifyFinished(Comms ? EGameplayActionResult::Succeeded : EGameplayActionResult::Failed);
		}
		return;
	}
	BoundComms = Comms;
	CachedRuntime = ActionRuntime;
	WaitedId = ToQueue.MessageId;
	Comms->OnMessageEnded.AddDynamic(this, &UGameplayAction_QueueComms::HandleMessageEnded);
}

void UGameplayAction_QueueComms::HandleMessageEnded(const FCommsMessage& Ended, bool bInterrupted)
{
	if (Ended.MessageId != WaitedId)
	{
		return;
	}
	Unbind();
	if (CachedRuntime)
	{
		CachedRuntime->NotifyFinished(EGameplayActionResult::Succeeded);
		CachedRuntime = nullptr;
	}
}

void UGameplayAction_QueueComms::OnCancelLatent(UGameplayActionRuntime* ActionRuntime)
{
	Unbind();
	CachedRuntime = nullptr;
}

void UGameplayAction_QueueComms::Unbind()
{
	if (BoundComms)
	{
		BoundComms->OnMessageEnded.RemoveDynamic(this, &UGameplayAction_QueueComms::HandleMessageEnded);
		BoundComms = nullptr;
	}
}

#if WITH_EDITOR
FString UGameplayAction_QueueComms::GetEditorSummary() const
{
	return FString::Printf(TEXT("Radio: %s"), *Message.Text.ToString().Left(40));
}
#endif
