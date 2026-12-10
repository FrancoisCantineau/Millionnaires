#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/GameplayEventContext.h"
#include "GameplayEventBus.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameplayEventReceived, const FEventContext&, Context);

/** Blueprint callback for SubscribeToEvent. */
DECLARE_DYNAMIC_DELEGATE_OneParam(FGameplayEventDelegate, const FEventContext&, Context);

/**
 * Bus pub/sub per Gameplay Tag. Shares instant events (ex : "Event.Door.Closed").
 * Doesn't stock persistant state and doesn't know anything about gameplay logic.
 *
 * Subscribing:
 * - Blueprint: SubscribeToEvent(Tag, Event) / UnsubscribeFromEvent. Bound objects that get destroyed
 *   are dropped automatically.
 * - C++: SubscribeNative(Tag, Owner, Lambda). With an Owner, the callback is skipped and removed
 *   once the owner is destroyed, so a forgotten Unsubscribe can no longer crash.
 * - bIncludeChildTags: listening to "Event.Door" also receives "Event.Door.Closed".
 */
UCLASS()
class GAMEPLAYCORE_API UGameplayEventBus : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Gameplay Core|Event Bus")
	void Broadcast(FGameplayTag EventTag, const FEventContext& Context);

	/** Helper : build and publish a FEventContext in a call. */
	UFUNCTION(BlueprintCallable, Category = "Gameplay Core|Event Bus", meta = (DefaultToSelf = "Sender"))
	void PublishEvent(FGameplayTag EventTag, AActor* Sender, AActor* Instigator = nullptr);

	/** Same as PublishEvent, with the optional details most listeners filter on (zone, item, severity...). */
	UFUNCTION(BlueprintCallable, Category = "Gameplay Core|Event Bus", meta = (DefaultToSelf = "Sender", AutoCreateRefTerm = "AdditionalTags"))
	void PublishEventWithDetails(FGameplayTag EventTag, AActor* Sender, const FGameplayTagContainer& AdditionalTags, float Magnitude = 0.f, FName Name = NAME_None, AActor* Instigator = nullptr);

	/** Shortcut for C++ callers: the bus of WorldContextObject's game instance, or null. */
	static UGameplayEventBus* Get(const UObject* WorldContextObject);

	/** Blueprint subscription to one tag (and optionally its child tags). */
	UFUNCTION(BlueprintCallable, Category = "Gameplay Core|Event Bus")
	void SubscribeToEvent(FGameplayTag EventTag, FGameplayEventDelegate Event, bool bIncludeChildTags = false);

	UFUNCTION(BlueprintCallable, Category = "Gameplay Core|Event Bus")
	void UnsubscribeFromEvent(FGameplayTag EventTag, FGameplayEventDelegate Event);

	/** Native subscription tied to Owner's lifetime (recommended). */
	FDelegateHandle SubscribeNative(FGameplayTag EventTag, const UObject* Owner, TFunction<void(const FEventContext&)> Callback, bool bIncludeChildTags = false);

	/** Native subscription without owner: you MUST call Unsubscribe before the captured objects die. */
	FDelegateHandle SubscribeNative(FGameplayTag EventTag, TFunction<void(const FEventContext&)> Callback);

	void Unsubscribe(FGameplayTag EventTag, FDelegateHandle Handle);

	/** Receives EVERY event. Prefer SubscribeToEvent to listen to one tag. */
	UPROPERTY(BlueprintAssignable, Category = "Gameplay Core|Event Bus")
	FOnGameplayEventReceived OnEventReceived;

private:
	struct FNativeSubscriber
	{
		TFunction<void(const FEventContext&)> Callback;
		TWeakObjectPtr<const UObject> Owner;
		bool bHasOwner = false;
		bool bIncludeChildTags = false;
	};

	struct FBlueprintSubscriber
	{
		FGameplayEventDelegate Delegate;
		bool bIncludeChildTags = false;
	};

	TMap<FGameplayTag, TMap<FDelegateHandle, FNativeSubscriber>> NativeSubscribersByTag;
	TMap<FGameplayTag, TArray<FBlueprintSubscriber>> BlueprintSubscribersByTag;
};
