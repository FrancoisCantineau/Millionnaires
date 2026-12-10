// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LightConfigAsset.h"
#include "Components/LightComponent.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Map/Events/IncidentManager.h"
#include "LightBaseComponent.generated.h"

class UMeshComponent;

/** Drives a lamp's light components and emissive meshes from a light config: on, off, flicker, power cuts. */
UCLASS(BlueprintType, Blueprintable)
class SHIPWORLD_API ULightBaseComponent : public UActorComponent
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ULightBaseComponent();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UFUNCTION(BlueprintCallable, Category = "Light")
    void SetEmissiveIntensity(float Value);

    // Auto-discovered at BeginPlay from every ULightComponent on this Actor — replaces the old
    // manual LinkedLightActor/LinkedPointLight/LightComponent single references.
    UPROPERTY(BlueprintReadOnly, Category = "Light")
    TArray<TObjectPtr<ULightComponent>> ControlledLights;

    // Auto-discovered at BeginPlay from mesh components carrying EmissiveMeshTag — replaces the
    // old single LightMesh + EmissiveMaterialSlot approach.
    UPROPERTY(BlueprintReadOnly, Category = "Light")
    TArray<TObjectPtr<UMeshComponent>> EmissiveMeshes;

    // Component Tag to look for when auto-discovering emissive meshes. Tag any mesh that should
    // react to this light's on/off/flicker/emergency state with this tag in the editor.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light")
    FName EmissiveMeshTag = "LightEmissive";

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

    // Populates ControlledLights and EmissiveMeshes from this Actor's components — called once
    // from BeginPlay.
    void DiscoverControlledComponents();

    // Re-derives the ACTUAL visual on/off state from bWantsToBeOn && bIsPowered, and applies it.
    // TurnOn/TurnOff/OnPowerFailure/OnPowerRestore all just update their own piece of state and
    // call this — it's the only place that ever touches ControlledLights/emissive directly for
    // normal (non-emergency) visuals.
    void RefreshLightState();

    // Applies a raw visual on/off WITHOUT touching bWantsToBeOn or bIsPowered — for temporary,
    // purely cosmetic overrides (e.g. a non-emergency lamp going dark during an incident) that
    // must not corrupt the lamp's real intent, so RefreshLightState() restores correctly after.
    void ApplyVisualState(bool bVisible);

public:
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

    /** If true, this specific lamp's forced flicker (PlayTemporaryFlicker) can happen even
     *  without power — e.g. the player's own flashlight, uniquely vulnerable to this monster's
     *  influence. Most decor lamps should leave this false and respect "no power = no light". */
    UPROPERTY(EditAnywhere, Category = "Light|Flicker")
    bool bTemporaryFlickerIgnoresPower = false;

    /** Forces a harsh, rapid flicker for Duration seconds regardless of this lamp's normal
     *  Flicker config, then restores whatever on/off state it had before. Use for scripted
     *  moments (e.g. the enemy's horror teleport) rather than the lamp's own ambient behavior.
     *  Whether this can happen without power is this lamp's OWN property
     *  (bTemporaryFlickerIgnoresPower), not something the caller decides per-call — so a caller
     *  triggering this on several lamps at once (decor + player equipment) doesn't need to know
     *  which ones are "special". */
    UFUNCTION(BlueprintCallable, Category = "Light")
    void PlayTemporaryFlicker(float Duration = 2.f, float FlickerRate = 12.f, float MinIntensityRatio = 0.1f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Emissive")
    FName EmissiveIntensityParamName = "EmissionMultiplicator";

    /** Power / alert zone of this lamp. Hierarchical: a cut on Zone.Quarter also reaches a lamp
     *  tagged Zone.Quarter.Deck2, a cut on Zone.Quarter.Deck2 only reaches that deck. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Zone")
    FGameplayTag ZoneType;

    /** When an incident reaches this lamp, it sputters this long (randomised x0.5..x1.5 so a
     *  corridor dies unevenly) before going dark / switching to emergency. 0 = immediate. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Zone", meta = (ClampMin = "0.0"))
    float IncidentSputterDuration = 0.8f;

    /** Deck index for incidents limited to one floor (FShipIncident::AffectedFloor). -1 = any. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Zone")
    int32 Floor = -1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Zone")
    bool bShouldStartOn = true;

private:
    bool bWantsToBeOn = true;
    bool bIsOn = true;
    bool bIsInEmergency = false;
    /** Non-emergency lamp kept dark by an incident (its own on/off intent is untouched). */
    bool bDarkenedByIncident = false;
    float PulseTime = 0.f;
    float Intensity = 0.f;
    bool bCancelFlickering = false;
    FLinearColor LightColor;
    
    FTimerHandle PulseTimerHandle;
    FTimerHandle FlickerTimerHandle;
    FTimerHandle ForcedFlickerTimerHandle;
    FTimerHandle ForcedFlickerEndTimerHandle;

    bool bWasOnBeforeForcedFlicker = false;
    bool bWasInEmergencyBeforeForcedFlicker = false;
    float ForcedFlickerMinRatio = 0.1f;

    void StartFlicker();
    void StopFlicker();
    void TriggerFlicker();
    void UpdatePulse();
    void ForcedFlickerTick();

    void SubscribeToIncidentManager();

    /** True while an active incident cuts or alerts this lamp's zone / floor. */
    bool IsAffectedByActiveIncident() const;
    void UnsubscribeFromIncidentManager();

    UFUNCTION()
    void OnIncidentTriggeredDelegate(FShipIncident Incident);
 
    UFUNCTION()
    void OnIncidentResolvedDelegate(FShipIncident Incident);
};