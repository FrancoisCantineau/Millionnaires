#pragma once

#include "CoreMinimal.h"
#include "Actions/GameplayActionBase.h"
#include "Comms/CommsSubsystem.h"
#include "GameplayAction_QueueComms.generated.h"

/**
 * Orchestrator action: queues a radio message on the ship comms (UCommsSubsystem, DialogueSystem).
 * With bWaitUntilPlayed the sequence waits until the message has been heard (or dropped).
 */
UCLASS(meta = (DisplayName = "Radio Message"))
class ORCHESTRATORDIALOGUEBRIDGE_API UGameplayAction_QueueComms : public UGameplayActionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comms")
	FCommsMessage Message;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comms")
	bool bWaitUntilPlayed = false;

	virtual EGameplayActionExecutionType GetExecutionType_Implementation() override;
	virtual void Execute_Implementation(const FEventContext& Context) override;
	virtual void ExecuteLatent_Implementation(UGameplayActionRuntime* ActionRuntime, const FEventContext& Context) override;
	virtual void OnCancelLatent(UGameplayActionRuntime* ActionRuntime) override;

#if WITH_EDITOR
	virtual FString GetEditorSummary() const override;
#endif

private:
	UFUNCTION()
	void HandleMessageEnded(const FCommsMessage& Ended, bool bInterrupted);

	void Unbind();

	UPROPERTY(Transient)
	TObjectPtr<UCommsSubsystem> BoundComms;

	UPROPERTY(Transient)
	TObjectPtr<UGameplayActionRuntime> CachedRuntime;

	FName WaitedId;
};
