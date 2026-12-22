// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LightConfigAsset.h"
#include "Components/LightComponent.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Map/Events/IncidentManager.h"
#include "LightBase.generated.h"

class UStaticMeshComponent;

/** A ship lamp actor: light components plus emissive meshes driven by ULightBaseComponent and the zone's power. */
UCLASS()
class SHIPWORLD_API ALightBase : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ALightBase();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, Category = "Light")
	void SetEmissiveIntensity(float Value);

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Light")
	ULightComponent* LightComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Light")
	UStaticMeshComponent* LightMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamp")
	ULightConfigAsset* LampConfigAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Flicker")
	UMaterialInterface* FlickerLightFunctionMaterial;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamp")
	bool bOverrideConfig = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamp", 
			  meta = (EditCondition = "bOverrideConfig"))
	FLightConfigStruct OverrideConfig;
	
	UPROPERTY(BlueprintReadOnly, Category = "Lamp|State")
	bool bIsPowered = true;

	void InitializeLight();

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void FlickerLight();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void PowerLight(bool bShouldPower);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Lamp")
	FLightConfigStruct GetActiveConfig() const;
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Lamp|Power")
	void OnPowerFailure();
	virtual void OnPowerFailure_Implementation();
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Lamp|Power")
	void OnPowerRestore();
	virtual void OnPowerRestore_Implementation();

	UFUNCTION(BlueprintCallable, Category = "Light")
	void TurnOn();
 
	UFUNCTION(BlueprintCallable, Category = "Light")
	void TurnOff();
	
	UFUNCTION(BlueprintCallable, Category = "Light")
    void SetEmergencyMode();
 
    UFUNCTION(BlueprintCallable, Category = "Light")
    void SetNormalMode();

	UFUNCTION(BlueprintCallable, Category = "Light")
	void SetIntensity(float NewIntensity);
 
	UFUNCTION(BlueprintCallable, Category = "Light")
	void SetColor(FLinearColor NewColor);

	/** Ambience: the lamp sputters for Duration seconds, then goes back to what it was.
	 *  Ignored (returns false) if the lamp is dark, in emergency, already sputtering or has
	 *  bAllowAmbientEffects off. */
	UFUNCTION(BlueprintCallable, Category = "Light|Ambience")
	bool Sputter(float Duration = 0.6f);

	/** Ambience: the lamp dies for OffDuration seconds (after a short sputter), then comes back.
	 *  Same rules as Sputter. */
	UFUNCTION(BlueprintCallable, Category = "Light|Ambience")
	bool BlinkOut(float OffDuration = 2.f);

	/** True while the lamp gives its normal light (on, powered, not in emergency, not sputtering). */
	UFUNCTION(BlueprintPure, Category = "Light")
	bool IsLit() const { return bIsOn && !bIsInEmergency && !bSputtering; }

	/** Lets the ambience (sputters, blackouts near the player) use this lamp. Off for lamps that
	 *  must stay steady (control room, story beats). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Ambience")
	bool bAllowAmbientEffects = true;
 
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Emissive")
	int32 EmissiveMaterialSlot = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Emissive")
	FName EmissiveIntensityParamName = "EmissionMultiplicator";

	/** Power / alert zone. Hierarchical: a cut on Zone.Quarter also reaches Zone.Quarter.Deck2. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Zone")
	FGameplayTag ZoneType;

	/** Deck index for incidents limited to one floor (FShipIncident::AffectedFloor). -1 = any. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Zone")
	int32 Floor = -1;

	/** When an incident reaches this lamp it sputters this long (x0.5..x1.5, so a corridor dies
	 *  unevenly) before going dark / switching to emergency. 0 = immediate. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Zone", meta = (ClampMin = "0.0"))
	float IncidentSputterDuration = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Zone")
	bool bShouldStartOn = true;

private:

	/** What the lamp wants (TurnOn/TurnOff); incidents never change it. */
	bool bWantsToBeOn = true;
	/** What is actually visible. */
	bool bIsOn = true;
	bool bIsInEmergency = false;
	/** Non-emergency lamp kept dark by an incident. */
	bool bDarkenedByIncident = false;
	bool bSputtering = false;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> OriginalLightFunction;

	FTimerHandle SputterTickHandle;
	FTimerHandle SputterEndHandle;

	void RefreshLightState();
	void ApplyVisualState(bool bVisible);
	void StartSputter(float Duration);
	void EndBlinkOut();
	void SputterTick();
	void EndSputter();
	bool IsAffectedByActiveIncident() const;
	float PulseTime = 0.f;

	float Intensity = 0.f;

	bool bCancelFlickering = false;

	FLinearColor LightColor;
	
	UPROPERTY()
	UMaterialInstanceDynamic* EmissiveDMI;
	
	FTimerHandle PulseTimerHandle;
	FTimerHandle FlickerTimerHandle;

	void InitEmissiveMaterial();
	

	void StartFlicker();
	void StopFlicker();
	void TriggerFlicker();
	void UpdatePulse();

	void SubscribeToIncidentManager();
	void UnsubscribeFromIncidentManager();

	UFUNCTION()
	void OnIncidentTriggeredDelegate(FShipIncident Incident);
 
	UFUNCTION()
	void OnIncidentResolvedDelegate(FShipIncident Incident);

	
};
