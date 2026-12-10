#include "Event/GameplayEventBus.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

void UGameplayEventBus::Broadcast(FGameplayTag EventTag, const FEventContext& Context)
{
	// Collect first (callbacks may subscribe/unsubscribe while running), walking up the tag hierarchy:
	// exact subscribers of EventTag, plus subscribers of a parent tag that asked for child tags.
	TArray<TFunction<void(const FEventContext&)>> NativeToCall;
	TArray<FGameplayEventDelegate> BlueprintToCall;

	for (FGameplayTag Tag = EventTag; Tag.IsValid(); Tag = Tag.RequestDirectParent())
	{
		const bool bExact = (Tag == EventTag);

		if (TMap<FDelegateHandle, FNativeSubscriber>* Subscribers = NativeSubscribersByTag.Find(Tag))
		{
			for (auto It = Subscribers->CreateIterator(); It; ++It)
			{
				const FNativeSubscriber& Sub = It.Value();
				if (Sub.bHasOwner && !Sub.Owner.IsValid())
				{
					It.RemoveCurrent(); // owner destroyed without unsubscribing
					continue;
				}
				if (bExact || Sub.bIncludeChildTags)
				{
					NativeToCall.Add(Sub.Callback);
				}
			}
		}

		if (TArray<FBlueprintSubscriber>* Subscribers = BlueprintSubscribersByTag.Find(Tag))
		{
			Subscribers->RemoveAll([](const FBlueprintSubscriber& Sub) { return !Sub.Delegate.IsBound(); });
			for (const FBlueprintSubscriber& Sub : *Subscribers)
			{
				if (bExact || Sub.bIncludeChildTags)
				{
					BlueprintToCall.Add(Sub.Delegate);
				}
			}
		}
	}

	for (const TFunction<void(const FEventContext&)>& Callback : NativeToCall)
	{
		Callback(Context);
	}

	for (const FGameplayEventDelegate& Delegate : BlueprintToCall)
	{
		Delegate.ExecuteIfBound(Context);
	}

	OnEventReceived.Broadcast(Context);
}

void UGameplayEventBus::PublishEvent(FGameplayTag EventTag, AActor* Sender, AActor* Instigator)
{
	Broadcast(EventTag, FEventContext::Make(EventTag, Sender, Instigator));
}

void UGameplayEventBus::PublishEventWithDetails(FGameplayTag EventTag, AActor* Sender, const FGameplayTagContainer& AdditionalTags, float Magnitude, FName Name, AActor* Instigator)
{
	FEventContext Context = FEventContext::Make(EventTag, Sender, Instigator);
	Context.AdditionalTags = AdditionalTags;
	Context.Magnitude = Magnitude;
	Context.Name = Name;
	Broadcast(EventTag, Context);
}

UGameplayEventBus* UGameplayEventBus::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UGameplayEventBus>() : nullptr;
}

void UGameplayEventBus::SubscribeToEvent(FGameplayTag EventTag, FGameplayEventDelegate Event, bool bIncludeChildTags)
{
	if (!EventTag.IsValid() || !Event.IsBound())
	{
		return;
	}

	TArray<FBlueprintSubscriber>& Subscribers = BlueprintSubscribersByTag.FindOrAdd(EventTag);
	for (FBlueprintSubscriber& Existing : Subscribers)
	{
		if (Existing.Delegate == Event)
		{
			Existing.bIncludeChildTags = bIncludeChildTags; // already subscribed: just update
			return;
		}
	}

	FBlueprintSubscriber& Sub = Subscribers.AddDefaulted_GetRef();
	Sub.Delegate = Event;
	Sub.bIncludeChildTags = bIncludeChildTags;
}

void UGameplayEventBus::UnsubscribeFromEvent(FGameplayTag EventTag, FGameplayEventDelegate Event)
{
	if (TArray<FBlueprintSubscriber>* Subscribers = BlueprintSubscribersByTag.Find(EventTag))
	{
		Subscribers->RemoveAll([&Event](const FBlueprintSubscriber& Sub) { return Sub.Delegate == Event; });
	}
}

FDelegateHandle UGameplayEventBus::SubscribeNative(FGameplayTag EventTag, const UObject* Owner, TFunction<void(const FEventContext&)> Callback, bool bIncludeChildTags)
{
	FDelegateHandle Handle = FDelegateHandle(FDelegateHandle::GenerateNewHandle);

	FNativeSubscriber Sub;
	Sub.Callback = MoveTemp(Callback);
	Sub.Owner = Owner;
	Sub.bHasOwner = (Owner != nullptr);
	Sub.bIncludeChildTags = bIncludeChildTags;

	NativeSubscribersByTag.FindOrAdd(EventTag).Add(Handle, MoveTemp(Sub));
	return Handle;
}

FDelegateHandle UGameplayEventBus::SubscribeNative(FGameplayTag EventTag, TFunction<void(const FEventContext&)> Callback)
{
	return SubscribeNative(EventTag, nullptr, MoveTemp(Callback), false);
}

void UGameplayEventBus::Unsubscribe(FGameplayTag EventTag, FDelegateHandle Handle)
{
	if (TMap<FDelegateHandle, FNativeSubscriber>* Subscribers = NativeSubscribersByTag.Find(EventTag))
	{
		Subscribers->Remove(Handle);
	}
}
