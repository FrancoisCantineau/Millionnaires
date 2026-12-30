// Ship lamp actor: ambient flicker, emergency mode and power cuts driven by UIncidentManager.

#include "Map/Light/LightBase.h"
#include "Comfort/PlayerComfort.h"
#include "ShipWorldTags.h"
#include "Map/Events/IncidentManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Components/StaticMeshComponent.h"
#include "Sound/SoundBase.h"

ALightBase::ALightBase()
{
	PrimaryActorTick.bCanEverTick = false;

	LightMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LightMesh"));
	RootComponent = LightMesh;
}

void ALightBase::BeginPlay()
{
	Super::BeginPlay();

	if (!LightComponent) return;

	InitializeLight();
	InitEmissiveMaterial();

	if (bShouldStartOn)
	{
		TurnOn();
	}
	else
	{
		TurnOff();
	}

	SubscribeToIncidentManager();

	// Streamed in (level instance, World Partition cell) while its zone is already cut.
	if (IsAffectedByActiveIncident())
	{
		SetEmergencyMode();
	}
}

void ALightBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnsubscribeFromIncidentManager();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ALightBase::InitializeLight()
{
	Intensity = LightComponent->Intensity;
	LightColor = LightComponent->LightColor;
	OriginalLightFunction = LightComponent->LightFunctionMaterial;
}

void ALightBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

FLightConfigStruct ALightBase::GetActiveConfig() const
{
	if (bOverrideConfig)
		return OverrideConfig;

	if (LampConfigAsset)
		return LampConfigAsset->LightConfig;

	return FLightConfigStruct();
}

void ALightBase::OnPowerFailure_Implementation()
{
	bIsPowered = false;
	PowerLight(false);
	RefreshLightState();
}

void ALightBase::OnPowerRestore_Implementation()
{
	bIsPowered = true;
	PowerLight(true);
	RefreshLightState();
}

void ALightBase::TurnOn()
{
	bWantsToBeOn = true;
	RefreshLightState();
}

void ALightBase::TurnOff()
{
	bWantsToBeOn = false;
	RefreshLightState();
}

void ALightBase::RefreshLightState()
{
	if (bIsInEmergency || bSputtering)
	{
		// Emergency and sputter own the visuals until they end.
		return;
	}

	const bool bVisible = bWantsToBeOn && bIsPowered && !bDarkenedByIncident;
	bIsOn = bVisible;

	if (IsValid(LightComponent))
	{
		LightComponent->SetVisibility(bVisible);
		if (bVisible)
		{
			LightComponent->SetIntensity(Intensity);
			LightComponent->SetLightColor(LightColor);
		}
	}
	SetEmissiveIntensity(bVisible ? 1.f : 0.f);

	if (bVisible && GetActiveConfig().Flicker.bShouldFlicker)
	{
		StartFlicker();
	}
	else
	{
		StopFlicker();
	}
}

void ALightBase::ApplyVisualState(bool bVisible)
{
	if (IsValid(LightComponent))
		LightComponent->SetVisibility(bVisible);
	SetEmissiveIntensity(bVisible ? 1.f : 0.f);
}

void ALightBase::SetEmergencyMode()
{
	const FLightConfigStruct Config = GetActiveConfig();
	StopFlicker();

	if (!Config.EmergencySettings.bIsEmergencyLight)
	{
		// Plain lamp: dark during the incident, its own on/off intent untouched.
		bDarkenedByIncident = true;
		bIsOn = false;
		ApplyVisualState(false);
		return;
	}

	bIsInEmergency = true;
	bIsOn = true;

	if (IsValid(LightComponent))
	{
		LightComponent->SetVisibility(true);
		LightComponent->SetLightColor(Config.EmergencySettings.EmergencyColor);
		LightComponent->SetIntensity(Config.EmergencySettings.EmergencyIntensity);

		if (IsValid(FlickerLightFunctionMaterial))
			LightComponent->SetLightFunctionMaterial(FlickerLightFunctionMaterial);
	}

	SetEmissiveIntensity(1.f);

	if (Config.EmergencySettings.bShouldPulse)
	{
		GetWorldTimerManager().SetTimer(PulseTimerHandle, this, &ALightBase::UpdatePulse, 0.016f, true);
	}
}

void ALightBase::SetNormalMode()
{
	bIsInEmergency = false;
	bDarkenedByIncident = false;

	GetWorldTimerManager().ClearTimer(PulseTimerHandle);

	if (IsValid(LightComponent) && IsValid(FlickerLightFunctionMaterial))
		LightComponent->SetLightFunctionMaterial(OriginalLightFunction);

	// Back to whatever the lamp wanted before the incident (the old code always turned it on).
	RefreshLightState();
}

void ALightBase::SetIntensity(float NewIntensity)
{
	if (IsValid(LightComponent) && bIsOn)
		LightComponent->SetIntensity(NewIntensity);
}

void ALightBase::SetColor(FLinearColor NewColor)
{
	if (IsValid(LightComponent) && bIsOn && !bIsInEmergency)
		LightComponent->SetLightColor(NewColor);
}

void ALightBase::InitEmissiveMaterial()
{
	if (!IsValid(LightMesh)) return;

	UMaterialInterface* Mat = LightMesh->GetMaterial(EmissiveMaterialSlot);
	if (!IsValid(Mat)) return;

	EmissiveDMI = UMaterialInstanceDynamic::Create(Mat, this);
	LightMesh->SetMaterial(EmissiveMaterialSlot, EmissiveDMI);
}

void ALightBase::SetEmissiveIntensity(float Value)
{
	if (!IsValid(EmissiveDMI)) return;
	EmissiveDMI->SetScalarParameterValue(EmissiveIntensityParamName, Value);
}

// --- Ambient flicker ------------------------------------------------------------------------

void ALightBase::StartFlicker()
{
	const FLightConfigStruct Config = GetActiveConfig();
	bCancelFlickering = false;

	float BaseDelay = 1.f / FMath::Max(Config.Flicker.FlickerSpeed, 0.1f);
	float RandomDelay = BaseDelay + FMath::RandRange(-Config.Flicker.FlickerFrequencyVariance, Config.Flicker.FlickerFrequencyVariance);
	RandomDelay = FMath::Max(RandomDelay, 0.05f);

	GetWorldTimerManager().SetTimer(FlickerTimerHandle, this, &ALightBase::TriggerFlicker, RandomDelay, false);
}

void ALightBase::StopFlicker()
{
	bCancelFlickering = true;
	GetWorldTimerManager().ClearTimer(FlickerTimerHandle);
}

void ALightBase::TriggerFlicker()
{
	const FLightConfigStruct Config = GetActiveConfig();
	if (!bIsOn || bIsInEmergency)
	{
		return;
	}

	if (FMath::FRand() < Config.Flicker.FlickerChance)
	{
		const float MinIntensity = Intensity * Config.Flicker.FlickerMinIntensityRatio;
		const float RandomIntensity = PlayerComfort::SoftenFlash(FMath::RandRange(MinIntensity, Intensity), Intensity);

		if (IsValid(LightComponent))
			LightComponent->SetIntensity(RandomIntensity);
		SetEmissiveIntensity(RandomIntensity / FMath::Max(Intensity, 1.f));

		if (Config.Sound.bSoundEnabled && IsValid(Config.Sound.FlickerSound))
		{
			UGameplayStatics::PlaySoundAtLocation(this, Config.Sound.FlickerSound, GetActorLocation(), Config.Sound.FlickerVolume);
		}

		FTimerHandle TempTimer;
		GetWorldTimerManager().SetTimer(TempTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (IsValid(LightComponent) && bIsOn && !bIsInEmergency && !bSputtering)
			{
				LightComponent->SetIntensity(Intensity);
				SetEmissiveIntensity(1.f);
			}
		}), FMath::Max(Config.Flicker.FlickerDuration, 0.01f), false);
	}

	if (!bCancelFlickering)
	{
		StartFlicker();
	}
}

void ALightBase::UpdatePulse()
{
	if (!IsValid(LightComponent)) return;
	const FLightConfigStruct Config = GetActiveConfig();

	PulseTime += 0.016f * Config.EmergencySettings.PulseSpeed;
	const float PulseValue = (FMath::Sin(PulseTime) * 0.5f) + 0.5f;

	const float MinI = Config.EmergencySettings.EmergencyIntensity * Config.EmergencySettings.PulseMinIntensityRatio;
	const float MaxI = Config.EmergencySettings.EmergencyIntensity * Config.EmergencySettings.PulseMaxIntensityRatio;

	LightComponent->SetIntensity(FMath::Lerp(MinI, MaxI, PulseValue));
	SetEmissiveIntensity(PulseValue);
}

// --- Sputter before an incident takes the lamp ----------------------------------------------

void ALightBase::StartSputter(float Duration)
{
	StopFlicker();
	bSputtering = true;
	GetWorldTimerManager().SetTimer(SputterTickHandle, this, &ALightBase::SputterTick, 1.f / 14.f, true);
	GetWorldTimerManager().SetTimer(SputterEndHandle, this, &ALightBase::EndSputter, Duration, false);
}

void ALightBase::SputterTick()
{
	const bool bDim = FMath::FRand() < 0.5f;
	if (IsValid(LightComponent))
	{
		LightComponent->SetVisibility(true);
		LightComponent->SetIntensity(bDim ? PlayerComfort::SoftenFlash(0.f, Intensity) : Intensity);
	}
	SetEmissiveIntensity(bDim ? PlayerComfort::SoftenFlash(0.f, 1.f) : 1.f);
}

void ALightBase::EndSputter()
{
	GetWorldTimerManager().ClearTimer(SputterTickHandle);
	bSputtering = false;

	if (IsValid(LightComponent))
		LightComponent->SetIntensity(Intensity);

	// The incident may have been resolved during the sputter.
	if (IsAffectedByActiveIncident())
	{
		SetEmergencyMode();
	}
	else
	{
		RefreshLightState();
	}
}

// --- Ambience -------------------------------------------------------------------------------

bool ALightBase::Sputter(float Duration)
{
	if (!bAllowAmbientEffects || !IsLit() || Duration <= 0.f)
	{
		return false;
	}
	// EndSputter restores the normal state (or emergency if an incident arrived meanwhile).
	StartSputter(Duration);
	return true;
}

bool ALightBase::BlinkOut(float OffDuration)
{
	if (!bAllowAmbientEffects || !IsLit() || OffDuration <= 0.f)
	{
		return false;
	}
	StopFlicker();
	bSputtering = true; // owns the visuals until EndBlinkOut
	ApplyVisualState(false);
	GetWorldTimerManager().SetTimer(SputterEndHandle, this, &ALightBase::EndBlinkOut, OffDuration, false);
	return true;
}

void ALightBase::EndBlinkOut()
{
	// Comes back with a short sputter, like a tired ballast.
	bSputtering = false;
	if (IsAffectedByActiveIncident())
	{
		SetEmergencyMode();
		return;
	}
	StartSputter(FMath::FRandRange(0.25f, 0.6f));
}

// --- Incidents ------------------------------------------------------------------------------

bool ALightBase::IsAffectedByActiveIncident() const
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
	const UIncidentManager* IM = GI ? GI->GetSubsystem<UIncidentManager>() : nullptr;
	return IsValid(IM) && IM->IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Light, ZoneType, Floor);
}

void ALightBase::SubscribeToIncidentManager()
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
	UIncidentManager* IM = GI ? GI->GetSubsystem<UIncidentManager>() : nullptr;
	if (!IsValid(IM)) return;

	IM->OnIncidentTriggered.AddUniqueDynamic(this, &ALightBase::OnIncidentTriggeredDelegate);
	IM->OnIncidentResolved.AddUniqueDynamic(this, &ALightBase::OnIncidentResolvedDelegate);
}

void ALightBase::UnsubscribeFromIncidentManager()
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
	UIncidentManager* IM = GI ? GI->GetSubsystem<UIncidentManager>() : nullptr;
	if (!IsValid(IM)) return;

	IM->OnIncidentTriggered.RemoveDynamic(this, &ALightBase::OnIncidentTriggeredDelegate);
	IM->OnIncidentResolved.RemoveDynamic(this, &ALightBase::OnIncidentResolvedDelegate);
}

void ALightBase::OnIncidentTriggeredDelegate(FShipIncident Incident)
{
	if (!UIncidentManager::DoesIncidentAffect(Incident, ShipWorldTags::Incident_AffectsSystem_Light, ZoneType, Floor)) return;

	if (bSputtering)
	{
		return; // EndSputter will see the incident.
	}
	if (bIsOn && !bIsInEmergency && !bDarkenedByIncident && IncidentSputterDuration > 0.f)
	{
		StartSputter(IncidentSputterDuration * FMath::FRandRange(0.5f, 1.5f));
		return;
	}
	SetEmergencyMode();
}

void ALightBase::OnIncidentResolvedDelegate(FShipIncident Incident)
{
	if (!UIncidentManager::DoesIncidentAffect(Incident, ShipWorldTags::Incident_AffectsSystem_Light, ZoneType, Floor)) return;

	// Overlapping cuts (deck + whole zone): stay dark until the last one is resolved.
	if (IsAffectedByActiveIncident() || bSputtering) return;

	SetNormalMode();
}
