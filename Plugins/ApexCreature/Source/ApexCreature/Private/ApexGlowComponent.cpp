#include "ApexGlowComponent.h"

#include "ApexCreatureSubsystem.h"

#include "Components/MeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

UApexGlowComponent::UApexGlowComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UApexGlowComponent::BeginPlay()
{
	Super::BeginPlay();
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->GetRootComponent())
	{
		return;
	}

	Light = NewObject<UPointLightComponent>(Owner, TEXT("ApexGlowLight"));
	Light->SetupAttachment(Owner->GetRootComponent());
	Light->SetRelativeLocation(FVector(0.f, 0.f, Height));
	Light->SetIntensity(0.f);
	Light->SetAttenuationRadius(Radius);
	Light->SetLightColor(Color);
	Light->RegisterComponent();

	if (UMaterialInterface* Material = BodyMaterial.LoadSynchronous())
	{
		TInlineComponentArray<UMeshComponent*> Meshes(Owner);
		for (UMeshComponent* Mesh : Meshes)
		{
			// The body must not block its own light.
			Mesh->SetCastShadow(false);
			for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
			{
				UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(Material, this);
				Mesh->SetMaterial(Slot, Instance);
				BodyMaterials.Add(Instance);
			}
		}
	}
}

void UApexGlowComponent::FadeOut(float Seconds)
{
	AlphaPerSecond = Seconds > 0.f ? -1.f / Seconds : -1000.f;
}

void UApexGlowComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	Alpha = FMath::Clamp(Alpha + AlphaPerSecond * DeltaTime, 0.f, 1.f);
	BreathTime += DeltaTime;
	const float Breath = 1.f - BreathDepth * (0.5f + 0.5f * FMath::Sin(BreathTime * UE_TWO_PI / FMath::Max(BreathSeconds, 0.1f)));

	const UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(this);
	const float Fed = Apex ? FMath::Clamp(Apex->GetSatiety(), 0.f, 1.f) : 0.f;
	const float Glow = Alpha * Breath;
	Glow01 = Glow * FMath::Lerp(0.6f, 1.f, Fed);

	if (Light)
	{
		Light->SetIntensity(FMath::Lerp(static_cast<float>(Intensity.X), static_cast<float>(Intensity.Y), Fed) * Glow);
	}
	for (UMaterialInstanceDynamic* Instance : BodyMaterials)
	{
		if (Instance)
		{
			Instance->SetScalarParameterValue(TEXT("Glow"), Glow * (1.f + Fed));
		}
	}
}
