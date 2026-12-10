#include "FlashlightEquipmentComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "FlashlightModule.h"
#include "GameFramework/Actor.h"
#include "InputTriggers.h"
#include "NativeGameplayTags.h"
#include "Event/GameplayEventBus.h"
#include "Engine/World.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Action_Flashlight_Toggle, "Action.Flashlight.Toggle");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Flashlight_On, "Event.Flashlight.On");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Flashlight_Off, "Event.Flashlight.Off");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Flashlight_BatteryLow, "Event.Flashlight.BatteryLow");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Flashlight_BatteryEmpty, "Event.Flashlight.BatteryEmpty");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Flashlight_Recharged, "Event.Flashlight.Recharged");
// Same name as the one declared by CreatureAI: declaring it on both sides keeps the plugins independent.
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Threat_Disturb, "Event.Threat.Disturb");


UFlashlightEquipmentComponent::UFlashlightEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // ticks only while the light is on
	PrimaryComponentTick.TickInterval = 0.f; // every frame while on: flicker must be smooth

	ToggleInputTag = TAG_Action_Flashlight_Toggle;
}

void UFlashlightEquipmentComponent::BeginPlay()
{
	Super::BeginPlay();

	CreateLightComponent();
	CurrentBatteryCharge = MaxBatteryCharge;

	if (bStartEquipped)
	{
		EquipFlashlight(MaxBatteryCharge);
	}

	if (bListenToThreatDisturb)
	{
		if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
		{
			TWeakObjectPtr<UFlashlightEquipmentComponent> WeakThis(this);
			ThreatDisturbHandle = Bus->SubscribeNative(TAG_Event_Threat_Disturb, this, [WeakThis](const FEventContext& Context)
			{
				if (UFlashlightEquipmentComponent* Self = WeakThis.Get())
				{
					Self->HandleThreatDisturb(Context);
				}
			});
		}
	}
}

void UFlashlightEquipmentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ThreatDisturbHandle.IsValid())
	{
		if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
		{
			Bus->Unsubscribe(TAG_Event_Threat_Disturb, ThreatDisturbHandle);
		}
		ThreatDisturbHandle.Reset();
	}
	if (SpotLightComponent)
	{
		SpotLightComponent->DestroyComponent();
		SpotLightComponent = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UFlashlightEquipmentComponent::CreateLightComponent()
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	USceneComponent* AttachPoint = Owner->FindComponentByClass<UCameraComponent>();
	if (!AttachPoint)
	{
		AttachPoint = Owner->GetRootComponent();
	}
	if (!AttachPoint)
	{
		UE_LOG(LogFlashlight, Warning, TEXT("%s: no camera or root to attach the flashlight to."), *Owner->GetName());
		return;
	}

	SpotLightComponent = NewObject<USpotLightComponent>(Owner, TEXT("FlashlightSpot"));
	SpotLightComponent->SetupAttachment(AttachPoint);
	SpotLightComponent->SetRelativeLocation(LightOffset);
	SpotLightComponent->SetIntensity(MaxIntensity);
	SpotLightComponent->SetOuterConeAngle(OuterConeAngle);
	SpotLightComponent->SetInnerConeAngle(InnerConeAngle);
	SpotLightComponent->SetAttenuationRadius(AttenuationRadius);
	SpotLightComponent->SetVisibility(false);
	SpotLightComponent->RegisterComponent();
}

void UFlashlightEquipmentComponent::ApplyLightSettings()
{
	CurrentBatteryCharge = FMath::Clamp(CurrentBatteryCharge, 0.f, MaxBatteryCharge);
	if (SpotLightComponent)
	{
		SpotLightComponent->SetOuterConeAngle(OuterConeAngle);
		SpotLightComponent->SetInnerConeAngle(FMath::Min(InnerConeAngle, OuterConeAngle));
		SpotLightComponent->SetAttenuationRadius(AttenuationRadius);
	}
	UpdateLightIntensity();
	BroadcastBattery();
}

void UFlashlightEquipmentComponent::EquipFlashlight(float InitialBatteryCharge)
{
	CurrentBatteryCharge = FMath::Clamp(InitialBatteryCharge, 0.0f, MaxBatteryCharge);
	bIsEquipped = true;
	BroadcastBattery();
}

void UFlashlightEquipmentComponent::UnequipFlashlight()
{
	TurnOff();
	bIsEquipped = false;
}

void UFlashlightEquipmentComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsOn)
	{
		SetComponentTickEnabled(false);
		return;
	}

	const float OldCharge = CurrentBatteryCharge;
	CurrentBatteryCharge = FMath::Max(0.0f, CurrentBatteryCharge - DrainRate * DeltaTime);

	if (CurrentBatteryCharge <= 0.0f)
	{
		BroadcastBattery();
		TurnOff();
		return;
	}

	// Broadcast once per lost percent, not every tick.
	const float PercentScale = 100.0f / MaxBatteryCharge;
	if (FMath::FloorToInt(OldCharge * PercentScale) != FMath::FloorToInt(CurrentBatteryCharge * PercentScale))
	{
		BroadcastBattery();
	}

	DipFactor = ComputeFlicker(DeltaTime);
	UpdateLightIntensity();
}

void UFlashlightEquipmentComponent::UpdateLightIntensity()
{
	if (SpotLightComponent && bIsOn)
	{
		// A real battery stays bright for most of its life and drops near the end.
		const float Alpha = FMath::Sqrt(FMath::Clamp(CurrentBatteryCharge / MaxBatteryCharge, 0.f, 1.f));
		SpotLightComponent->SetIntensity(FMath::Lerp(MinIntensity, MaxIntensity, Alpha) * DipFactor);
	}
}

float UFlashlightEquipmentComponent::ComputeFlicker(float DeltaTime)
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 1.f;
	}
	const float Now = World->GetTimeSeconds();

	if (Now < DipEndTime)
	{
		return DipFactor; // inside a dip
	}

	// Chance of a new dip this frame: interference, then low battery.
	float DipsPerSecond = 0.f;
	float CutChance = 0.f; // chance that a dip is a real blackout (intensity 0)
	if (Now < InterferenceEndTime)
	{
		DipsPerSecond = FMath::Lerp(2.f, 14.f, InterferenceStrength);
		CutChance = InterferenceStrength * 0.7f;
	}
	const float Percent = GetBatteryPercentage();
	if (LowBatteryFlickerThreshold > 0.f && Percent < LowBatteryFlickerThreshold)
	{
		const float LowAlpha = 1.f - Percent / LowBatteryFlickerThreshold;
		DipsPerSecond = FMath::Max(DipsPerSecond, LowBatteryFlickerRate * LowAlpha);
	}

	if (DipsPerSecond > 0.f && FMath::FRand() < DipsPerSecond * DeltaTime)
	{
		const bool bCut = FMath::FRand() < CutChance;
		DipFactor = bCut ? 0.f : FMath::FRandRange(0.15f, 0.6f);
		DipEndTime = Now + (bCut ? FMath::FRandRange(0.08f, 0.3f) : FMath::FRandRange(0.04f, 0.16f));
		return DipFactor;
	}
	return 1.f;
}

void UFlashlightEquipmentComponent::Interfere(float Duration, float Strength)
{
	const UWorld* World = GetWorld();
	if (!World || Duration <= 0.f)
	{
		return;
	}
	const float Resistance = FMath::Clamp(InterferenceResistance, 0.f, 1.f);
	Strength *= 1.f - Resistance;
	Duration *= 1.f - 0.5f * Resistance;
	if (Strength <= 0.f || Duration <= 0.f)
	{
		return;
	}
	const float Now = World->GetTimeSeconds();
	const float NewEnd = Now + Duration;
	if (Now >= InterferenceEndTime || Strength >= InterferenceStrength)
	{
		InterferenceStrength = FMath::Clamp(Strength, 0.f, 1.f);
	}
	InterferenceEndTime = FMath::Max(InterferenceEndTime, NewEnd);
}

void UFlashlightEquipmentComponent::HandleThreatDisturb(const FEventContext& Context)
{
	const AActor* Owner = GetOwner();
	if (!Owner || InterferenceRadius <= 0.f)
	{
		return;
	}
	FVector ThreatLocation = Context.Location;
	if (ThreatLocation.IsZero() && Context.Sender.IsValid())
	{
		ThreatLocation = Context.Sender->GetActorLocation();
	}
	const float Distance = FVector::Dist(Owner->GetActorLocation(), ThreatLocation);
	if (Distance > InterferenceRadius)
	{
		return;
	}
	// Full strength in the inner third, fading to 0.2 at the edge.
	const float Alpha = FMath::Clamp((Distance - InterferenceRadius / 3.f) / (InterferenceRadius * 2.f / 3.f), 0.f, 1.f);
	const float Strength = FMath::Lerp(1.f, 0.2f, Alpha);
	const float Duration = Context.Magnitude > 0.f ? Context.Magnitude : ThreatInterferenceDuration;
	Interfere(Duration, Strength);
}

bool UFlashlightEquipmentComponent::IsDisturbed() const
{
	const UWorld* World = GetWorld();
	return World && World->GetTimeSeconds() < InterferenceEndTime;
}

void UFlashlightEquipmentComponent::PublishToggle(bool bOn) const
{
	if (!bPublishOnEventBus)
	{
		return;
	}
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->PublishEvent(bOn ? FGameplayTag(TAG_Event_Flashlight_On) : FGameplayTag(TAG_Event_Flashlight_Off), GetOwner(), GetOwner());
	}
}

void UFlashlightEquipmentComponent::RechargeBattery(float Amount, bool bFullRecharge)
{
	const float OldCharge = CurrentBatteryCharge;
	CurrentBatteryCharge = bFullRecharge ? MaxBatteryCharge : FMath::Clamp(CurrentBatteryCharge + Amount, 0.0f, MaxBatteryCharge);
	BroadcastBattery();
	UpdateLightIntensity();
	if (CurrentBatteryCharge > OldCharge && bPublishOnEventBus)
	{
		if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
		{
			Bus->PublishEventWithDetails(TAG_Event_Flashlight_Recharged, GetOwner(), FGameplayTagContainer(), GetBatteryPercentage(), NAME_None, GetOwner());
		}
	}
}

void UFlashlightEquipmentComponent::ToggleFlashlight()
{
	if (bIsOn)
	{
		TurnOff();
	}
	else
	{
		TurnOn();
	}
}

void UFlashlightEquipmentComponent::TurnOn()
{
	if (bIsOn || !bIsEquipped || CurrentBatteryCharge <= 0.0f || !SpotLightComponent)
	{
		return;
	}

	bIsOn = true;
	DipFactor = 1.f;
	SpotLightComponent->SetVisibility(true);
	UpdateLightIntensity();
	SetComponentTickEnabled(true);
	OnToggled.Broadcast(true);
	PublishToggle(true);
}

void UFlashlightEquipmentComponent::TurnOff()
{
	if (!bIsOn)
	{
		return;
	}

	bIsOn = false;
	if (SpotLightComponent)
	{
		SpotLightComponent->SetVisibility(false);
	}
	SetComponentTickEnabled(false);
	OnToggled.Broadcast(false);
	PublishToggle(false);
}

float UFlashlightEquipmentComponent::GetBatteryPercentage() const
{
	return MaxBatteryCharge > 0.0f ? 100.0f * CurrentBatteryCharge / MaxBatteryCharge : 0.0f;
}

void UFlashlightEquipmentComponent::BroadcastBattery()
{
	const float Percent = GetBatteryPercentage();
	OnBatteryChanged.Broadcast(Percent);

	// Once per crossing (tutorials, crew remarks, HUD): low under the flicker threshold, then empty.
	const bool bLow = Percent <= LowBatteryFlickerThreshold;
	const bool bEmpty = CurrentBatteryCharge <= 0.f;
	if (bLow != bLowBatteryAnnounced || bEmpty != bEmptyBatteryAnnounced)
	{
		const bool bPublishLow = bLow && !bLowBatteryAnnounced;
		const bool bPublishEmpty = bEmpty && !bEmptyBatteryAnnounced;
		bLowBatteryAnnounced = bLow;
		bEmptyBatteryAnnounced = bEmpty;
		UGameplayEventBus* Bus = bPublishOnEventBus ? UGameplayEventBus::Get(this) : nullptr;
		if (Bus && bPublishLow)
		{
			Bus->PublishEventWithDetails(TAG_Event_Flashlight_BatteryLow, GetOwner(), FGameplayTagContainer(), Percent, NAME_None, GetOwner());
		}
		if (Bus && bPublishEmpty)
		{
			Bus->PublishEvent(TAG_Event_Flashlight_BatteryEmpty, GetOwner(), GetOwner());
		}
	}
}

void UFlashlightEquipmentComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	if (ToggleInputTag.IsValid() && Tag == ToggleInputTag && TogglePress.IsNewPress(TriggerEvent))
	{
		ToggleFlashlight();
	}
}

FInstancedStruct UFlashlightEquipmentComponent::CaptureState_Implementation() const
{
	FFlashlightSaveData Data;
	Data.BatteryCharge = CurrentBatteryCharge;
	Data.bEquipped = bIsEquipped;
	Data.bOn = bIsOn;
	return FInstancedStruct::Make(Data);
}

void UFlashlightEquipmentComponent::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FFlashlightSaveData* Data = InState.GetPtr<FFlashlightSaveData>();
	if (!Data)
	{
		return;
	}
	if (Data->bEquipped)
	{
		EquipFlashlight(Data->BatteryCharge);
	}
	else
	{
		UnequipFlashlight();
		CurrentBatteryCharge = FMath::Clamp(Data->BatteryCharge, 0.f, MaxBatteryCharge);
		BroadcastBattery();
	}
	if (Data->bOn && Data->bEquipped)
	{
		TurnOn();
	}
	else
	{
		TurnOff();
	}
}
