#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RemoteOperationCombatBridge.generated.h"

class UAbilitySystemComponent;
struct FEventContext;
struct FOnAttributeChangeData;

/**
 * PROJECT GLUE between RemoteOperation and CombatCore: while someone drives a remote machine
 * (Event.Remote.Linked), their body's health is watched; any loss (creature, fall, fire) yanks
 * the cable (URemoteOperatorComponent::NotifyBodyHit). Disable this plugin and only engine
 * damage (Apply Damage) does it.
 */
UCLASS()
class REMOTEOPERATIONCOMBATBRIDGE_API URemoteOperationCombatBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleLinked(const FEventContext& Context);
	void HandleUnlinked(const FEventContext& Context);
	void HandleHealthChanged(const FOnAttributeChangeData& Data, TWeakObjectPtr<AActor> Body);
	void StopWatching(AActor* Body);

	struct FWatch
	{
		TWeakObjectPtr<UAbilitySystemComponent> AbilitySystem;
		FDelegateHandle Handle;
	};

	TMap<TWeakObjectPtr<AActor>, FWatch> Watched;
	FDelegateHandle LinkedHandle;
	FDelegateHandle UnlinkedHandle;
};
