#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "InteractionInterface.h"
#include "MetroServicePanelComponent.generated.h"

class UAudioComponent;

UENUM(BlueprintType)
enum class EMetroPanelRole : uint8
{
	/** On a station: restarts it when dormant, shows its state otherwise. */
	StationConsole,
	/** On a train: repairs it on site when it broke down (takes time, makes noise). */
	TrainRepair
};

/**
 * An invisible box the player uses on a station console or on a train's service hatch.
 * Place and size it in the Blueprint over the console screen / the hatch. The screen itself
 * (text, lights) is the Blueprint's job: listen to OnPanelMessage and OnRepairStateChanged.
 */
UCLASS(ClassGroup = (Metro), meta = (BlueprintSpawnableComponent))
class METRO_API UMetroServicePanelComponent : public UBoxComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	UMetroServicePanelComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Metro")
	EMetroPanelRole Role = EMetroPanelRole::StationConsole;

	/** Station console: the station it drives. None = the owner's (AMetroStation), or the station
	 *  the owner is attached under. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Metro", meta = (EditCondition = "Role == EMetroPanelRole::StationConsole"))
	FName StationId;

	/** The station or train this panel works on (resolved). */
	UFUNCTION(BlueprintPure, Category = "Metro")
	FName GetTargetId() const;

	UFUNCTION(BlueprintPure, Category = "Metro")
	bool IsRepairing() const { return Repairer.IsValid(); }

	/** Last thing the console said ("No power...", "Station back in service"). */
	UFUNCTION(BlueprintPure, Category = "Metro")
	FText GetLastMessage() const { return LastMessage; }

	/** The console has something to show (result of a use). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Metro")
	void OnPanelMessage(const FText& Message, bool bSuccess);

	/** A repair started, paused (repairer walked away), progressed or ended. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Metro")
	void OnRepairStateChanged(bool bRepairing, float Progress01);

	/** Stops an on-site repair (the progress is kept). */
	UFUNCTION(BlueprintCallable, Category = "Metro")
	void StopRepair();

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	TWeakObjectPtr<AActor> Repairer;

	/** The worker had a controller when the work began: without one since, it is a body left behind.
	 *  A machine driven from a distance may never have one. */
	bool bWorkerWasControlled = false;
	FText LastMessage;
	float NoiseCountdown = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> LoopAudio;

	void UseConsole(AActor* Interactor);
	void StartRepair(AActor* Interactor);
	void SetMessage(const FText& Message, bool bSuccess);
};
