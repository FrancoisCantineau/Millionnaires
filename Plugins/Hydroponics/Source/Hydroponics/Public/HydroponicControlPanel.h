#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "HydroponicControlPanel.generated.h"

class UPointLightComponent;
class USoundBase;
class UStaticMeshComponent;

/**
 * The desk of a farm, placed by hand. Stopped farm: Interact restarts it, slowly and loudly (pumps
 * wake up, and so does what sleeps next to them). Running farm: Interact pours the compost carried
 * into the tank; with nothing to pour, it changes what will be planted next.
 */
UCLASS(Blueprintable)
class HYDROPONICS_API AHydroponicControlPanel : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AHydroponicControlPanel();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hydroponics")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Red: stopped or missing something. Amber: restarting. Green: growing. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hydroponics")
	TObjectPtr<UPointLightComponent> StatusLight;

	/** Zone of the farm (Project Settings > Hydroponics > Farms). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics")
	FGameplayTag Zone;

	/** Seconds for the pumps to come back. No need to stay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics", meta = (ClampMin = "0.0", Units = "s"))
	float StartSeconds = 20.f;

	/** How loud the pumps are for the AI while they restart (0 = silent), every two seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics", meta = (ClampMin = "0.0"))
	float StartLoudness = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics|Sound")
	TObjectPtr<USoundBase> StartSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics|Sound")
	TObjectPtr<USoundBase> PourSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics|Sound")
	TObjectPtr<USoundBase> SelectSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics|Sound")
	TObjectPtr<USoundBase> DeniedSound;

	UFUNCTION(BlueprintPure, Category = "Hydroponics")
	bool IsStarting() const { return SecondsLeft > 0.f; }

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleFarmChanged(FGameplayTag ChangedZone);

	/** Every NoiseStep seconds while the pumps restart. */
	void TickStart();
	void StopStart();
	void RefreshLight();
	void Play(USoundBase* Sound) const;

	static constexpr float NoiseStep = 2.f;

	FTimerHandle StartTimer;
	float SecondsLeft = 0.f;
	TWeakObjectPtr<AActor> Starter;
};
