// Fill out your copyright notice in the Description page of Project Settings.


#include "Map/Light/LightBaseComponent.h"
#include "Comfort/PlayerComfort.h"
#include "ShipWorldTags.h"
#include "Map/Events/IncidentManager.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Components/MeshComponent.h"
#include "Components/LightComponent.h"
#include "Sound/SoundBase.h"
#include "Materials/MaterialInterface.h"

ULightBaseComponent::ULightBaseComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void ULightBaseComponent::BeginPlay()
{
    Super::BeginPlay();

    DiscoverControlledComponents();

    if (ControlledLights.Num() > 0)
    {
        InitializeLight();
    }

    if (bShouldStartOn)
        TurnOn();
    else
        TurnOff();

    SubscribeToIncidentManager();

    // A lamp streamed in (level instance, World Partition cell) while its zone is already cut
    // must start in the incident state, not lit.
    if (IsAffectedByActiveIncident())
    {
        SetEmergencyMode();
    }
}

void ULightBaseComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    Super::EndPlay(EndPlayReason);
    UnsubscribeFromIncidentManager();
}

void ULightBaseComponent::DiscoverControlledComponents()
{
    AActor* Owner = GetOwner();
    if (!Owner)
    {
        return;
    }

    // Auto-discover every ULightComponent on this Actor — no more manual LinkedLightActor wiring
    // per instance.
    Owner->GetComponents<ULightComponent>(ControlledLights);

    // Auto-discover only the mesh components explicitly tagged as emissive — avoids the old
    // "first StaticMeshComponent found" guesswork when an Actor has several meshes.
    TArray<UMeshComponent*> AllMeshes;
    Owner->GetComponents<UMeshComponent>(AllMeshes);

    EmissiveMeshes.Reset();
    for (UMeshComponent* Mesh : AllMeshes)
    {
        if (Mesh && Mesh->ComponentHasTag(EmissiveMeshTag))
        {
            EmissiveMeshes.Add(Mesh);
        }
    }
}

void ULightBaseComponent::InitializeLight()
{
    // Cache the first discovered light's authored values as the shared "on" baseline applied to
    // every controlled light on this Actor.
    Intensity = ControlledLights[0]->Intensity;
    LightColor = ControlledLights[0]->LightColor;
}

FLightConfigStruct ULightBaseComponent::GetActiveConfig() const
{
    if (bOverrideConfig)
        return OverrideConfig;

    if (LampConfigAsset)
        return LampConfigAsset->LightConfig;

    return FLightConfigStruct();
}

void ULightBaseComponent::OnPowerFailure_Implementation()
{
    bIsPowered = false;
    PowerLight(false);
    RefreshLightState();
}

void ULightBaseComponent::OnPowerRestore_Implementation()
{
    bIsPowered = true;
    PowerLight(true);
    RefreshLightState();
}

void ULightBaseComponent::TurnOn()
{
    bWantsToBeOn = true;
    RefreshLightState();
}

void ULightBaseComponent::TurnOff()
{
    bWantsToBeOn = false;
    RefreshLightState();
}

void ULightBaseComponent::RefreshLightState()
{
    if (bIsInEmergency)
    {
        // Emergency has its own separate visual, applied by SetEmergencyMode — don't fight it.
        return;
    }

    if (bDarkenedByIncident)
    {
        // An incident keeps this lamp dark whatever TurnOn/TurnOff asks; SetNormalMode lifts it.
        StopFlicker();
        ApplyVisualState(false);
        return;
    }

    const bool bShouldActuallyBeOn = bWantsToBeOn && bIsPowered;
    bIsOn = bShouldActuallyBeOn;

    for (ULightComponent* Light : ControlledLights)
    {
        if (IsValid(Light))
        {
            Light->SetVisibility(bShouldActuallyBeOn);
            if (bShouldActuallyBeOn)
            {
                Light->SetIntensity(Intensity);
                Light->SetLightColor(LightColor);
            }
        }
    }

    SetEmissiveIntensity(bShouldActuallyBeOn ? 1.f : 0.f);

    if (bShouldActuallyBeOn)
    {
        const FLightConfigStruct Config = GetActiveConfig();
        if (Config.Flicker.bShouldFlicker)
            StartFlicker();
    }
    else
    {
        StopFlicker();
    }
}

void ULightBaseComponent::ApplyVisualState(bool bVisible)
{
    for (ULightComponent* Light : ControlledLights)
    {
        if (IsValid(Light))
            Light->SetVisibility(bVisible);
    }

    SetEmissiveIntensity(bVisible ? 1.f : 0.f);
}

void ULightBaseComponent::SetEmergencyMode()
{
    const FLightConfigStruct Config = GetActiveConfig();

    if (!Config.EmergencySettings.bIsEmergencyLight)
    {
        // Not a true emergency light — this incident just dims it cosmetically, WITHOUT
        // changing bWantsToBeOn or bIsPowered, so RefreshLightState() restores the real prior
        // intent correctly once the incident resolves (this was the original SetNormalMode bug).
        bDarkenedByIncident = true;
        StopFlicker();
        ApplyVisualState(false);
        return;
    }
    bIsInEmergency = true;

    for (ULightComponent* Light : ControlledLights)
    {
        if (IsValid(Light))
        {
            Light->SetVisibility(true);
            Light->SetLightColor(Config.EmergencySettings.EmergencyColor);
            Light->SetIntensity(Config.EmergencySettings.EmergencyIntensity);

            if (IsValid(FlickerLightFunctionMaterial))
                Light->SetLightFunctionMaterial(FlickerLightFunctionMaterial);
        }
    }

    SetEmissiveIntensity(1.f);

    if (Config.EmergencySettings.bShouldPulse)
    {
        GetWorld()->GetTimerManager().SetTimer(
            PulseTimerHandle,
            this,
            &ULightBaseComponent::UpdatePulse,
            0.016f,
            true
        );
    }
}

void ULightBaseComponent::SetNormalMode()
{
    bIsInEmergency = false;
    bDarkenedByIncident = false;
    bCancelFlickering = false;

    GetWorld()->GetTimerManager().ClearTimer(PulseTimerHandle);

    // Re-derives from bWantsToBeOn && bIsPowered — neither was ever touched by the emergency
    // detour above, so this correctly restores whatever the lamp actually wanted to be.
    RefreshLightState();
}

void ULightBaseComponent::SetIntensity(float NewIntensity)
{
    if (!bIsOn)
        return;

    for (ULightComponent* Light : ControlledLights)
    {
        if (IsValid(Light))
            Light->SetIntensity(NewIntensity);
    }
}

void ULightBaseComponent::SetColor(FLinearColor NewColor)
{
    if (!bIsOn || bIsInEmergency)
        return;

    for (ULightComponent* Light : ControlledLights)
    {
        if (IsValid(Light))
            Light->SetLightColor(NewColor);
    }
}

void ULightBaseComponent::PlayTemporaryFlicker(float Duration, float FlickerRate, float MinIntensityRatio)
{
    if (!bIsPowered && !bTemporaryFlickerIgnoresPower)
    {
        return; // this lamp respects "no power = no light" — see bTemporaryFlickerIgnoresPower
    }

    // Suspend any ambient flicker loop first — this forced effect runs on its own timer and
    // shouldn't fight with StartFlicker/TriggerFlicker for control of the intensity.
    StopFlicker();

    // Save EVERY relevant piece of state, not just on/off — a lamp in Emergency mode must return
    // to Emergency mode afterward, not just "on", or it silently loses that state for good.
    bWasOnBeforeForcedFlicker = bIsOn;
    bWasInEmergencyBeforeForcedFlicker = bIsInEmergency;
    ForcedFlickerMinRatio = FMath::Clamp(MinIntensityRatio, 0.f, 1.f);

    bIsOn = true;
    bIsInEmergency = false; // suspended for the duration of the forced effect

    const float TickInterval = 1.f / FMath::Max(FlickerRate, 0.1f);

    GetWorld()->GetTimerManager().SetTimer(
        ForcedFlickerTimerHandle,
        this,
        &ULightBaseComponent::ForcedFlickerTick,
        TickInterval,
        true
    );

    GetWorld()->GetTimerManager().SetTimer(
        ForcedFlickerEndTimerHandle,
        [this]()
        {
            GetWorld()->GetTimerManager().ClearTimer(ForcedFlickerTimerHandle);

            // Restore exactly the state the lamp had before this forced effect started —
            // an incident still reaching the lamp wins (it may have started during the flicker),
            // then Emergency, the most specific prior state.
            if (IsAffectedByActiveIncident() || bWasInEmergencyBeforeForcedFlicker)
                SetEmergencyMode();
            else if (bWasOnBeforeForcedFlicker)
                TurnOn();
            else
                TurnOff();
        },
        Duration,
        false
    );
}

void ULightBaseComponent::ForcedFlickerTick()
{
    const bool bDim = FMath::FRand() < 0.5f;
    const float TargetIntensity = bDim ? PlayerComfort::SoftenFlash(Intensity * ForcedFlickerMinRatio, Intensity) : Intensity;
    const float NormalizedIntensity = TargetIntensity / FMath::Max(Intensity, 1.f);

    for (ULightComponent* Light : ControlledLights)
    {
        if (IsValid(Light))
            Light->SetIntensity(TargetIntensity);
    }

    SetEmissiveIntensity(NormalizedIntensity);
}

void ULightBaseComponent::SetEmissiveIntensity(float Value)
{
    for (UMeshComponent* Mesh : EmissiveMeshes)
    {
        if (!IsValid(Mesh))
            continue;

        // Materials without this parameter are silently skipped — no manual slot bookkeeping
        // needed, and a partially-emissive mesh (e.g. a screen with a non-emissive frame in
        // another slot) is unaffected automatically.
        Mesh->SetScalarParameterValueOnMaterials(EmissiveIntensityParamName, Value);
    }
}

void ULightBaseComponent::StartFlicker()
{
    const FLightConfigStruct Config = GetActiveConfig();

    // Was never reset after StopFlicker() before — without this, TurnOff() -> TurnOn() would
    // silently never flicker again, since the loop guard in TriggerFlicker() stayed true forever.
    bCancelFlickering = false;

    float BaseDelay = 1.f / FMath::Max(Config.Flicker.FlickerSpeed, 0.1f);
    float RandomDelay = BaseDelay + FMath::RandRange(
        -Config.Flicker.FlickerFrequencyVariance,
        Config.Flicker.FlickerFrequencyVariance
    );
    RandomDelay = FMath::Max(RandomDelay, 0.05f);

    GetWorld()->GetTimerManager().SetTimer(
        FlickerTimerHandle,
        this,
        &ULightBaseComponent::TriggerFlicker,
        RandomDelay,
        false
    );
}

void ULightBaseComponent::StopFlicker()
{
    bCancelFlickering = true;
    GetWorld()->GetTimerManager().ClearTimer(FlickerTimerHandle);
}

void ULightBaseComponent::TriggerFlicker()
{
    const FLightConfigStruct Config = GetActiveConfig();

    float Roll = FMath::FRand();
    if (Roll < Config.Flicker.FlickerChance)
    {
        float MinIntensity = Intensity * Config.Flicker.FlickerMinIntensityRatio;
        float RandomIntensity = PlayerComfort::SoftenFlash(FMath::RandRange(MinIntensity, Intensity), Intensity);
        float NormalizedIntensity = RandomIntensity / FMath::Max(Intensity, 1.f);

        for (ULightComponent* Light : ControlledLights)
        {
            if (IsValid(Light))
                Light->SetIntensity(RandomIntensity);
        }

        SetEmissiveIntensity(NormalizedIntensity);

        if (Config.Sound.bSoundEnabled && IsValid(Config.Sound.FlickerSound))
        {
            UGameplayStatics::PlaySoundAtLocation(
                this,
                Config.Sound.FlickerSound,
                GetOwner()->GetActorLocation(),
                Config.Sound.FlickerVolume
            );
        }

        FTimerHandle TempTimer;
        GetWorld()->GetTimerManager().SetTimer(TempTimer, [this]()
        {
            if (bIsOn && !bIsInEmergency)
            {
                for (ULightComponent* Light : ControlledLights)
                {
                    if (IsValid(Light))
                        Light->SetIntensity(Intensity);
                }
                SetEmissiveIntensity(1.f);
            }
        }, Config.Flicker.FlickerDuration, false);
    }

    if (!bCancelFlickering)
        StartFlicker();
}

void ULightBaseComponent::UpdatePulse()
{
    if (!IsValid(GetWorld()))
        return;

    const FLightConfigStruct Config = GetActiveConfig();

    PulseTime += 0.016f * Config.EmergencySettings.PulseSpeed;
    float PulseValue = (FMath::Sin(PulseTime) * 0.5f) + 0.5f;

    float MinI = Config.EmergencySettings.EmergencyIntensity * Config.EmergencySettings.PulseMinIntensityRatio;
    float MaxI = Config.EmergencySettings.EmergencyIntensity * Config.EmergencySettings.PulseMaxIntensityRatio;

    float NewIntensity = FMath::Lerp(MinI, MaxI, PulseValue);

    for (ULightComponent* Light : ControlledLights)
    {
        if (IsValid(Light))
            Light->SetIntensity(NewIntensity);
    }

    SetEmissiveIntensity(PulseValue);
}

void ULightBaseComponent::SubscribeToIncidentManager()
{
    UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
    UIncidentManager* IM = GI ? GI->GetSubsystem<UIncidentManager>() : nullptr;
    if (!IsValid(IM)) return;

    IM->OnIncidentTriggered.AddUniqueDynamic(this, &ULightBaseComponent::OnIncidentTriggeredDelegate);
    IM->OnIncidentResolved.AddUniqueDynamic(this, &ULightBaseComponent::OnIncidentResolvedDelegate);
}

void ULightBaseComponent::UnsubscribeFromIncidentManager()
{
    UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
    UIncidentManager* IM = GI ? GI->GetSubsystem<UIncidentManager>() : nullptr;
    if (!IsValid(IM)) return;

    IM->OnIncidentTriggered.RemoveDynamic(this, &ULightBaseComponent::OnIncidentTriggeredDelegate);
    IM->OnIncidentResolved.RemoveDynamic(this, &ULightBaseComponent::OnIncidentResolvedDelegate);
}

bool ULightBaseComponent::IsAffectedByActiveIncident() const
{
    UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
    const UIncidentManager* IM = GI ? GI->GetSubsystem<UIncidentManager>() : nullptr;
    return IsValid(IM) && IM->IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Light, ZoneType, Floor);
}

void ULightBaseComponent::OnIncidentTriggeredDelegate(FShipIncident Incident)
{
    if (!UIncidentManager::DoesIncidentAffect(Incident, ShipWorldTags::Incident_AffectsSystem_Light, ZoneType, Floor)) return;

    // A lit lamp sputters before dying; the end of the forced flicker sees the active incident
    // and switches to the emergency / dark state itself.
    if (bIsOn && !bIsInEmergency && !bDarkenedByIncident && IncidentSputterDuration > 0.f)
    {
        PlayTemporaryFlicker(IncidentSputterDuration * FMath::FRandRange(0.5f, 1.5f), 14.f, 0.f);
        return;
    }

    SetEmergencyMode();
}

void ULightBaseComponent::OnIncidentResolvedDelegate(FShipIncident Incident)
{
    if (!UIncidentManager::DoesIncidentAffect(Incident, ShipWorldTags::Incident_AffectsSystem_Light, ZoneType, Floor)) return;

    // Two overlapping cuts (deck + whole zone): stay dark until the last one is resolved.
    if (IsAffectedByActiveIncident()) return;

    SetNormalMode();
}
