#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "InteractionInterface.h"
#include "ShortcutHandleComponent.generated.h"

class UAudioComponent;
class UShortcutComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShortcutWork, bool, bWorking, float, Progress01);

/**
 * What the player aims at to open a shortcut: an invisible box over a bolt, a ladder's catch, a pile of
 * debris. It needs a UShortcutComponent on the same actor.
 *
 * On the right side: interact once to start working, again to stop. The work takes WorkSeconds, makes a
 * noise the AI hears, pauses when the worker walks away and keeps its progress. On the wrong side: it says
 * why it does not open, and the player now knows about the shortcut. Once open, it shows nothing.
 */
UCLASS(ClassGroup = (Shortcuts), meta = (BlueprintSpawnableComponent))
class SHIPSHORTCUTS_API UShortcutHandleComponent : public UBoxComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	UShortcutHandleComponent();

	/** Prompt on the right side ("Lift the bar"). Empty = game text Shortcut.Prompt.Open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut")
	FText OpenPrompt;

	/** Seconds of work for one step. 0 = at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut", meta = (ClampMin = "0.0", Units = "s"))
	float WorkSeconds = 1.5f;

	/** The worker must stay this close, or the work pauses. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut", meta = (ClampMin = "50.0", Units = "cm"))
	float Reach = 220.f;

	/** How loud the work is for the AI (0 = silent), every NoiseInterval seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Noise", meta = (ClampMin = "0.0"))
	float NoiseLoudness = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Noise", meta = (ClampMin = "0.2", Units = "s"))
	float NoiseInterval = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Sound")
	TObjectPtr<USoundBase> WorkLoopSound;

	/** Tried from the wrong side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Sound")
	TObjectPtr<USoundBase> DeniedSound;

	UFUNCTION(BlueprintPure, Category = "Shortcut")
	bool IsWorking() const { return Worker.IsValid(); }

	/** Null when nobody works on it. */
	UFUNCTION(BlueprintPure, Category = "Shortcut")
	AActor* GetWorker() const { return Worker.Get(); }

	/** Progress of the current step. */
	UFUNCTION(BlueprintPure, Category = "Shortcut")
	float GetProgress01() const { return Progress01; }

	/** Work started, went on (each tick) or stopped. */
	UPROPERTY(BlueprintAssignable, Category = "Shortcut")
	FOnShortcutWork OnWork;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Open: out of the way of whoever looks through the doorway. */
	UFUNCTION()
	void HandleOpened(bool bFromSave);

	UFUNCTION()
	void HandleClosed();

	UShortcutComponent* GetShortcut() const;
	void StopWork();
	void FinishStep();

	TWeakObjectPtr<AActor> Worker;

	/** The worker had a controller when the work began: without one since, it is a body left behind.
	 *  A machine driven from a distance may never have one. */
	bool bWorkerWasControlled = false;
	float Progress01 = 0.f;
	float NoiseCountdown = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> LoopAudio;
};
