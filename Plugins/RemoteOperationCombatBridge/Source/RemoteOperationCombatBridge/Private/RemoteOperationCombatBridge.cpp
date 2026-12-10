#include "RemoteOperationCombatBridge.h"

#include "RemoteOperationTags.h"
#include "RemoteOperatorComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameplayAbilitySystem/Attributes/BaseAttributeSet.h"
#include "GameplayEffectTypes.h"

bool URemoteOperationCombatBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void URemoteOperationCombatBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld))
	{
		LinkedHandle = Bus->SubscribeNative(RemoteOperationTags::Event_Remote_Linked, this,
			[this](const FEventContext& Context) { HandleLinked(Context); });
		UnlinkedHandle = Bus->SubscribeNative(RemoteOperationTags::Event_Remote_Unlinked, this,
			[this](const FEventContext& Context) { HandleUnlinked(Context); });
	}
}

void URemoteOperationCombatBridge::Deinitialize()
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		Bus->Unsubscribe(RemoteOperationTags::Event_Remote_Linked, LinkedHandle);
		Bus->Unsubscribe(RemoteOperationTags::Event_Remote_Unlinked, UnlinkedHandle);
	}
	TArray<TWeakObjectPtr<AActor>> Bodies;
	Watched.GetKeys(Bodies);
	for (const TWeakObjectPtr<AActor>& Body : Bodies)
	{
		StopWatching(Body.Get());
	}
	Watched.Reset();
	Super::Deinitialize();
}

void URemoteOperationCombatBridge::HandleLinked(const FEventContext& Context)
{
	AActor* Body = Context.Instigator.Get();
	if (!Body || Watched.Contains(Body))
	{
		return; // switching machines keeps the watch
	}
	UAbilitySystemComponent* AbilitySystem = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Body);
	if (!AbilitySystem)
	{
		return;
	}
	FWatch Watch;
	Watch.AbilitySystem = AbilitySystem;
	Watch.Handle = AbilitySystem->GetGameplayAttributeValueChangeDelegate(UBaseAttributeSet::GetHealthAttribute())
		.AddUObject(this, &URemoteOperationCombatBridge::HandleHealthChanged, TWeakObjectPtr<AActor>(Body));
	Watched.Add(Body, Watch);
}

void URemoteOperationCombatBridge::HandleUnlinked(const FEventContext& Context)
{
	AActor* Body = Context.Instigator.Get();
	if (!Body)
	{
		return;
	}
	// A machine switch unlinks then links again: keep watching while still operating.
	const URemoteOperatorComponent* Operator = Body->FindComponentByClass<URemoteOperatorComponent>();
	if (Operator && Operator->IsOperating())
	{
		return;
	}
	StopWatching(Body);
}

void URemoteOperationCombatBridge::StopWatching(AActor* Body)
{
	if (!Body)
	{
		return;
	}
	if (FWatch* Watch = Watched.Find(Body))
	{
		if (UAbilitySystemComponent* AbilitySystem = Watch->AbilitySystem.Get())
		{
			AbilitySystem->GetGameplayAttributeValueChangeDelegate(UBaseAttributeSet::GetHealthAttribute()).Remove(Watch->Handle);
		}
		Watched.Remove(Body);
	}
}

void URemoteOperationCombatBridge::HandleHealthChanged(const FOnAttributeChangeData& Data, TWeakObjectPtr<AActor> Body)
{
	AActor* Actor = Body.Get();
	if (!Actor || Data.NewValue >= Data.OldValue)
	{
		return;
	}
	if (URemoteOperatorComponent* Operator = Actor->FindComponentByClass<URemoteOperatorComponent>())
	{
		Operator->NotifyBodyHit(Data.OldValue - Data.NewValue, nullptr);
	}
}
