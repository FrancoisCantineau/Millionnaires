#include "PlanetWeatherInterferenceComponent.h"

#include "Comfort/PlayerComfort.h"
#include "PlanetWeatherSubsystem.h"
#include "PlanetWeatherTags.h"

#include "Components/AudioComponent.h"
#include "Components/MeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

UPlanetWeatherInterferenceComponent::UPlanetWeatherInterferenceComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
	Effect = PlanetWeatherTags::Effect_Interference;
}

void UPlanetWeatherInterferenceComponent::BeginPlay()
{
	Super::BeginPlay();
	BuildMaterials();

	if (StaticLoop && GetOwner())
	{
		StaticAudio = UGameplayStatics::SpawnSoundAttached(StaticLoop, GetOwner()->GetRootComponent(), NAME_None,
			FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, /*bStopWhenAttachedToDestroyed*/ true,
			/*VolumeMultiplier*/ 0.001f, 1.f, 0.f, nullptr, nullptr, /*bAutoDestroy*/ false);
	}
	if (UPlanetWeatherSubsystem* Weather = UPlanetWeatherSubsystem::Get(this))
	{
		Weather->OnGlitch.AddDynamic(this, &UPlanetWeatherInterferenceComponent::HandleGlitch);
	}
}

void UPlanetWeatherInterferenceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPlanetWeatherSubsystem* Weather = UPlanetWeatherSubsystem::Get(this))
	{
		Weather->OnGlitch.RemoveDynamic(this, &UPlanetWeatherInterferenceComponent::HandleGlitch);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DelayedGlitch);
	}
	if (StaticAudio)
	{
		StaticAudio->Stop();
		StaticAudio = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UPlanetWeatherInterferenceComponent::BuildMaterials()
{
	Materials.Reset();
	AActor* Owner = GetOwner();
	if (!Owner || MaterialParameter.IsNone())
	{
		return;
	}
	TArray<UMeshComponent*> Meshes;
	Owner->GetComponents(Meshes);
	for (UMeshComponent* Mesh : Meshes)
	{
		for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
		{
			UMaterialInterface* Material = Mesh->GetMaterial(Slot);
			float Unused = 0.f;
			if (!Material || !Material->GetScalarParameterValue(FHashedMaterialParameterInfo(MaterialParameter), Unused))
			{
				continue;
			}
			if (UMaterialInstanceDynamic* Dynamic = Mesh->CreateDynamicMaterialInstance(Slot, Material))
			{
				Materials.Add(Dynamic);
			}
		}
	}
}

void UPlanetWeatherInterferenceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UPlanetWeatherSubsystem* Weather = UPlanetWeatherSubsystem::Get(this);
	const float Steady = Weather ? FMath::Clamp(Weather->GetEffect(Effect) * Sensitivity, 0.f, 1.f) : 0.f;
	// A glitch flickers instead of holding still.
	const float Burst = IsGlitching() ? GlitchStrength * PlayerComfort::SoftenFlash(FMath::FRandRange(0.5f, 1.f), 0.75f) : 0.f;
	Strength = FMath::Max(Steady, Burst);
	ApplyStrength();
}

void UPlanetWeatherInterferenceComponent::ApplyStrength()
{
	for (UMaterialInstanceDynamic* Dynamic : Materials)
	{
		if (Dynamic)
		{
			Dynamic->SetScalarParameterValue(MaterialParameter, Strength);
		}
	}
	if (StaticAudio)
	{
		StaticAudio->SetVolumeMultiplier(FMath::Max(Strength * MaxVolume, 0.001f));
	}
	if (FMath::Abs(Strength - LastBroadcast) > 0.02f)
	{
		LastBroadcast = Strength;
		OnInterferenceChanged.Broadcast(Strength);
	}
}

bool UPlanetWeatherInterferenceComponent::IsGlitching() const
{
	const UWorld* World = GetWorld();
	return World && World->GetTimeSeconds() < GlitchUntil;
}

void UPlanetWeatherInterferenceComponent::HandleGlitch(float Duration, float InStrength)
{
	const float Chance = FMath::Clamp(InStrength * Sensitivity, 0.f, 1.f);
	UWorld* World = GetWorld();
	if (!bReactToGlitches || !World || FMath::FRand() > Chance)
	{
		return;
	}
	// Not every screen at the same frame: a wave through the ship.
	FTimerDelegate Delegate = FTimerDelegate::CreateWeakLambda(this, [this, Duration, InStrength]()
	{
		StartGlitch(Duration, InStrength);
	});
	World->GetTimerManager().SetTimer(DelayedGlitch, Delegate, FMath::FRandRange(0.01f, 0.35f), false);
}

void UPlanetWeatherInterferenceComponent::StartGlitch(float Duration, float InStrength)
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	GlitchUntil = World->GetTimeSeconds() + Duration;
	GlitchStrength = FMath::Clamp(InStrength * FMath::Max(Sensitivity, 1.f), 0.f, 1.f);
	if (GlitchSound && GetOwner())
	{
		UGameplayStatics::PlaySoundAtLocation(this, GlitchSound, GetOwner()->GetActorLocation(), FMath::Lerp(0.4f, 1.f, GlitchStrength));
	}
	OnGlitch.Broadcast(Duration, GlitchStrength);
}
