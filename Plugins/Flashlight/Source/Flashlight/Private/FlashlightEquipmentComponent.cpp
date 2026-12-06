#include "FlashlightEquipmentComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "FlashlightModule.h"
#include "GameFramework/Actor.h"
#include "InputTriggers.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Action_Flashlight_Toggle, "Action.Flashlight.Toggle");


UFlashlightEquipmentComponent::UFlashlightEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // ticks only while the light is on
	PrimaryComponentTick.TickInterval = 0.1f;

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
}

void UFlashlightEquipmentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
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

	UpdateLightIntensity();
}

void UFlashlightEquipmentComponent::UpdateLightIntensity()
{
	if (SpotLightComponent && bIsOn)
	{
		const float Alpha = CurrentBatteryCharge / MaxBatteryCharge;
		SpotLightComponent->SetIntensity(FMath::Lerp(MinIntensity, MaxIntensity, Alpha));
	}
}

void UFlashlightEquipmentComponent::RechargeBattery(float Amount, bool bFullRecharge)
{
	CurrentBatteryCharge = bFullRecharge ? MaxBatteryCharge : FMath::Clamp(CurrentBatteryCharge + Amount, 0.0f, MaxBatteryCharge);
	BroadcastBattery();
	UpdateLightIntensity();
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
	SpotLightComponent->SetVisibility(true);
	UpdateLightIntensity();
	SetComponentTickEnabled(true);
	OnToggled.Broadcast(true);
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
}

float UFlashlightEquipmentComponent::GetBatteryPercentage() const
{
	return MaxBatteryCharge > 0.0f ? 100.0f * CurrentBatteryCharge / MaxBatteryCharge : 0.0f;
}

void UFlashlightEquipmentComponent::BroadcastBattery()
{
	OnBatteryChanged.Broadcast(GetBatteryPercentage());
}

void UFlashlightEquipmentComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	if (ToggleInputTag.IsValid() && Tag == ToggleInputTag && TogglePress.IsNewPress(TriggerEvent))
	{
		ToggleFlashlight();
	}
}
