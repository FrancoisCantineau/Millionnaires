#include "PlanetWeatherRig.h"

#include "Comfort/PlayerComfort.h"
#include "PlanetWeatherEventDefinition.h"
#include "PlanetWeatherLog.h"
#include "PlanetWeatherSettings.h"
#include "PlanetWeatherTags.h"

#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "UObject/ConstructorHelpers.h"

namespace PlanetWeatherRigPrivate
{
	/** Radius of /Engine/BasicShapes/Sphere. */
	constexpr float EngineSphereRadius = 50.f;
	/** How fast a flash pulse dies (1/s). */
	constexpr float FlashDecay = 11.f;

	// Shell material parameters (see the README).
	const FName StormAmount(TEXT("StormAmount"));
	const FName StormSize(TEXT("StormSize"));
	const FName StormBand(TEXT("StormBand"));
	const FName StormBandWidth(TEXT("StormBandWidth"));
	const FName StormCenter(TEXT("StormCenter"));
	const FName StormColor(TEXT("StormColor"));
	const FName AuroraAmount(TEXT("AuroraAmount"));
	const FName AuroraColor(TEXT("AuroraColor"));
	const FName HazeAmount(TEXT("HazeAmount"));
	const FName HazeColor(TEXT("HazeColor"));
	const FName LightningFlash(TEXT("LightningFlash"));
	const FName LightningDir(TEXT("LightningDir"));
	const FName LightningColor(TEXT("LightningColor"));
	const FName SunDir(TEXT("SunDir"));
	const FName SunAmount(TEXT("SunAmount"));
	const FName PoleAxis(TEXT("PoleAxis"));
	const FName EmissiveScale(TEXT("EmissiveScale"));
}

APlanetWeatherRig::APlanetWeatherRig()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Shell = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shell"));
	Shell->SetupAttachment(Root);
	// Placed in world space around the planet, whatever the rig's own position.
	Shell->SetUsingAbsoluteLocation(true);
	Shell->SetUsingAbsoluteRotation(true);
	Shell->SetUsingAbsoluteScale(true);
	Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shell->SetCollisionProfileName(TEXT("NoCollision"));
	Shell->SetCastShadow(false);
	Shell->SetGenerateOverlapEvents(false);
	Shell->bVisibleInRayTracing = false;
	Shell->bReceivesDecals = false;
	Shell->SetCanEverAffectNavigation(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Shell->SetStaticMesh(SphereMesh.Object);
	}
}

// ---------------------------------------------------------------------------------------------
// Planet and shell
// ---------------------------------------------------------------------------------------------

AActor* APlanetWeatherRig::ResolvePlanet() const
{
	if (Planet)
	{
		return Planet;
	}
	if (AActor* Cached = CachedPlanet.Get(); Cached && Cached->ActorHasTag(PlanetTag))
	{
		return Cached;
	}
	if (UWorld* World = GetWorld(); World && !PlanetTag.IsNone())
	{
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->ActorHasTag(PlanetTag))
			{
				CachedPlanet = *It;
				return *It;
			}
		}
	}
	return nullptr;
}

UStaticMeshComponent* APlanetWeatherRig::FindPlanetMesh() const
{
	const AActor* PlanetActor = ResolvePlanet();
	if (!PlanetActor)
	{
		return nullptr;
	}
	if (UStaticMeshComponent* Cached = CachedPlanetMesh.Get(); Cached && Cached->GetOwner() == PlanetActor && Cached->GetStaticMesh())
	{
		return Cached;
	}
	TInlineComponentArray<UStaticMeshComponent*> Meshes;
	PlanetActor->GetComponents(Meshes);
	UStaticMeshComponent* Best = nullptr;
	float BestRadius = -1.f;
	for (UStaticMeshComponent* Mesh : Meshes)
	{
		if (Mesh && Mesh->GetStaticMesh() && Mesh->Bounds.SphereRadius > BestRadius)
		{
			Best = Mesh;
			BestRadius = Mesh->Bounds.SphereRadius;
		}
	}
	CachedPlanetMesh = Best;
	return Best;
}

void APlanetWeatherRig::FitShell()
{
	if (!Shell)
	{
		return;
	}
	UStaticMeshComponent* PlanetMesh = FindPlanetMesh();
	if (!PlanetMesh)
	{
		Shell->SetVisibility(false);
		return;
	}
	const FBoxSphereBounds LocalBounds = PlanetMesh->GetStaticMesh()->GetBounds();
	const FVector Extent = LocalBounds.BoxExtent;

	// The thinnest axis is the pole (rings, if any, stretch the two others).
	int32 Pole = 2;
	if (Extent.X <= Extent.Y && Extent.X <= Extent.Z)
	{
		Pole = 0;
	}
	else if (Extent.Y <= Extent.X && Extent.Y <= Extent.Z)
	{
		Pole = 1;
	}
	const float PolarRadius = FMath::Max(Extent[Pole], 1.f);

	FVector Radii(PolarRadius);
	const FTransform PlanetTransform = PlanetMesh->GetComponentTransform();
	switch (Fit)
	{
	case EPlanetShellFit::Oblate:
		Radii = FVector(PolarRadius / FMath::Max(1.f - Oblateness, 0.5f));
		Radii[Pole] = PolarRadius;
		break;
	case EPlanetShellFit::Sphere:
		break;
	case EPlanetShellFit::Manual:
	{
		const float Scale = FMath::Max(PlanetTransform.GetMaximumAxisScale(), KINDA_SMALL_NUMBER);
		Radii = FVector(ManualRadius / Scale);
		break;
	}
	}

	const FTransform Local(FQuat::Identity, LocalBounds.Origin, Radii * ShellMargin / PlanetWeatherRigPrivate::EngineSphereRadius);
	Shell->SetWorldTransform(Local * PlanetTransform);
	Shell->SetVisibility(true);

	FVector LocalAxes[3] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
	LocalAxes[0][(Pole + 1) % 3] = 1.f;
	LocalAxes[1][(Pole + 2) % 3] = 1.f;
	LocalAxes[2][Pole] = 1.f;
	AxisX = PlanetTransform.TransformVectorNoScale(LocalAxes[0]).GetSafeNormal();
	AxisY = PlanetTransform.TransformVectorNoScale(LocalAxes[1]).GetSafeNormal();
	AxisZ = PlanetTransform.TransformVectorNoScale(LocalAxes[2]).GetSafeNormal();
	LastPlanetTransform = PlanetTransform;
}

FVector APlanetWeatherRig::LocalToWorldDirection(const FVector& LocalDirection) const
{
	return (AxisX * LocalDirection.X + AxisY * LocalDirection.Y + AxisZ * LocalDirection.Z).GetSafeNormal();
}

void APlanetWeatherRig::EnsureMaterial()
{
	UMaterialInterface* Wanted = ShellMaterial;
	if (!Wanted)
	{
		Wanted = GetDefault<UPlanetWeatherSettings>()->ShellMaterial.LoadSynchronous();
	}
	if (!Wanted)
	{
		Shell->SetVisibility(false);
		return;
	}
	if (!ShellMID || ShellMID->Parent != Wanted)
	{
		ShellMID = UMaterialInstanceDynamic::Create(Wanted, this);
		// Never saved with the level (the editor preview builds it too).
		ShellMID->SetFlags(RF_Transient);
		Shell->SetMaterial(0, ShellMID);
	}
}

ULightComponent* APlanetWeatherRig::FindLight(AActor* Actor) const
{
	return Actor ? Actor->FindComponentByClass<ULightComponent>() : nullptr;
}

// ---------------------------------------------------------------------------------------------
// Life
// ---------------------------------------------------------------------------------------------

void APlanetWeatherRig::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	FitShell();
	EnsureMaterial();

	UWorld* World = GetWorld();
	if (World && !World->IsGameWorld() && bPreviewInEditor)
	{
		FLook Look;
		Look.Storm = PreviewStorm;
		Look.Aurora = PreviewAurora;
		Look.Haze = PreviewHaze;
		Look.StormEvent = PreviewEvent;
		Look.AuroraEvent = PreviewEvent;
		Look.HazeEvent = PreviewEvent;
		Look.StormSite = PreviewSite;
		ApplyLook(Look);
	}
}

void APlanetWeatherRig::BeginPlay()
{
	Super::BeginPlay();
	FitShell();
	EnsureMaterial();
	Pulses.Reset();

	if (ULightComponent* SunLight = FindLight(Sun))
	{
		SunBaseIntensity = SunLight->Intensity;
		SunBaseColor = SunLight->GetLightColor();
		if (SunLight->Mobility != EComponentMobility::Movable)
		{
			UE_LOG(LogPlanetWeather, Warning, TEXT("%s: the sun %s is not Movable, eclipses and flares cannot change it."), *GetName(), *Sun->GetName());
		}
	}
	if (ULightComponent* ShineLight = FindLight(PlanetShine))
	{
		ShineBaseIntensity = ShineLight->Intensity;
		ShineBaseColor = ShineLight->GetLightColor();
		if (ShineLight->Mobility != EComponentMobility::Movable)
		{
			UE_LOG(LogPlanetWeather, Warning, TEXT("%s: the planet-shine %s is not Movable, strikes cannot flash it."), *GetName(), *PlanetShine->GetName());
		}
	}
	bLightsCaptured = true;
	GlobalCollection = GetDefault<UPlanetWeatherSettings>()->GlobalParameters.LoadSynchronous();

	if (UPlanetWeatherSubsystem* Subsystem = UPlanetWeatherSubsystem::Get(this))
	{
		Weather = Subsystem;
		Subsystem->OnStrike.AddDynamic(this, &APlanetWeatherRig::HandleStrike);
	}
	else
	{
		UE_LOG(LogPlanetWeather, Warning, TEXT("%s: no Planet Weather subsystem, the rig stays still."), *GetName());
	}
	if (!ResolvePlanet())
	{
		UE_LOG(LogPlanetWeather, Warning, TEXT("%s: no planet (set Planet or tag an actor %s)."), *GetName(), *PlanetTag.ToString());
	}
}

void APlanetWeatherRig::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPlanetWeatherSubsystem* Subsystem = Weather.Get())
	{
		Subsystem->OnStrike.RemoveDynamic(this, &APlanetWeatherRig::HandleStrike);
	}
	for (TPair<FGuid, TObjectPtr<AActor>>& Pair : VisualActors)
	{
		if (Pair.Value)
		{
			Pair.Value->Destroy();
		}
	}
	VisualActors.Reset();
	Super::EndPlay(EndPlayReason);
}

double APlanetWeatherRig::GetTimeNow() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetRealTimeSeconds() : 0.0;
}

void APlanetWeatherRig::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Follow the planet if it moves (orbit, scripted scene).
	if (const UStaticMeshComponent* PlanetMesh = FindPlanetMesh())
	{
		if (!PlanetMesh->GetComponentTransform().Equals(LastPlanetTransform, 1.f))
		{
			FitShell();
		}
	}

	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		// Editor preview: random strikes in the preview storm.
		if (bPreviewInEditor && PreviewStrikesPerSecond > 0.f && GetTimeNow() >= NextPreviewStrike)
		{
			const float Spread = FMath::DegreesToRadians((PreviewEvent ? PreviewEvent->StormSizeDegrees : 20.f) * 1.2f);
			const FVector Center = UPlanetWeatherSubsystem::SiteToLocalDirection(PreviewSite);
			AddStrike(FMath::VRandCone(Center, Spread), FMath::FRandRange(0.4f, 1.f),
				PreviewEvent ? PreviewEvent->LightningColor : FLinearColor(0.75f, 0.85f, 1.f));
			NextPreviewStrike = GetTimeNow() + FMath::FRandRange(0.5f, 1.5f) / PreviewStrikesPerSecond;
		}
		UpdateFlash();
		if (ShellMID)
		{
			ShellMID->SetScalarParameterValue(PlanetWeatherRigPrivate::LightningFlash, CurrentFlash);
			ShellMID->SetVectorParameterValue(PlanetWeatherRigPrivate::LightningDir, FLinearColor(LightningWorldDir));
			ShellMID->SetVectorParameterValue(PlanetWeatherRigPrivate::LightningColor, LightningColor);
		}
		return;
	}

	FLook Look;
	if (const UPlanetWeatherSubsystem* Subsystem = Weather.Get())
	{
		Look.Storm = Subsystem->GetEffect(PlanetWeatherTags::Effect_Storm);
		Look.Aurora = Subsystem->GetEffect(PlanetWeatherTags::Effect_Aurora);
		Look.Haze = Subsystem->GetEffect(PlanetWeatherTags::Effect_Haze);
		Look.Darkness = Subsystem->GetEffect(PlanetWeatherTags::Effect_Darkness);
		Look.SunFlare = Subsystem->GetEffect(PlanetWeatherTags::Effect_SunFlare);
		Look.Interference = Subsystem->GetEffect(PlanetWeatherTags::Effect_Interference);

		FPlanetWeatherActiveEvent Source;
		if (Subsystem->GetStrongestEventFor(PlanetWeatherTags::Effect_Storm, Source))
		{
			Look.StormEvent = Source.Definition;
			Look.StormSite = Source.Site;
		}
		if (Subsystem->GetStrongestEventFor(PlanetWeatherTags::Effect_Aurora, Source))
		{
			Look.AuroraEvent = Source.Definition;
		}
		if (Subsystem->GetStrongestEventFor(PlanetWeatherTags::Effect_Haze, Source))
		{
			Look.HazeEvent = Source.Definition;
		}
	}

	UpdateFlash();
	ApplyLook(Look);
	ApplyLights(Look);
	ApplyGlobalParameters(Look);
	SyncVisualActors();
}

// ---------------------------------------------------------------------------------------------
// Look
// ---------------------------------------------------------------------------------------------

void APlanetWeatherRig::ApplyLook(const FLook& Look)
{
	if (!ShellMID)
	{
		return;
	}
	namespace P = PlanetWeatherRigPrivate;

	FVector SunDirection = FVector::UpVector;
	if (Sun)
	{
		// A directional light shines along its forward vector: the sun is the other way.
		SunDirection = -Sun->GetActorForwardVector();
	}

	const UPlanetWeatherEventDefinition* StormDef = Look.StormEvent;
	ShellMID->SetScalarParameterValue(P::StormAmount, Look.Storm);
	ShellMID->SetScalarParameterValue(P::StormSize, FMath::DegreesToRadians(StormDef ? StormDef->StormSizeDegrees : 20.f));
	ShellMID->SetScalarParameterValue(P::StormBand, StormDef ? StormDef->BandWrap : 0.f);
	ShellMID->SetScalarParameterValue(P::StormBandWidth, FMath::DegreesToRadians(StormDef ? StormDef->BandWidthDegrees : 8.f));
	ShellMID->SetVectorParameterValue(P::StormCenter, FLinearColor(LocalToWorldDirection(UPlanetWeatherSubsystem::SiteToLocalDirection(Look.StormSite))));
	ShellMID->SetVectorParameterValue(P::StormColor, StormDef ? StormDef->Tint : FLinearColor(1.f, 0.96f, 0.88f));

	ShellMID->SetScalarParameterValue(P::AuroraAmount, Look.Aurora);
	ShellMID->SetVectorParameterValue(P::AuroraColor, Look.AuroraEvent ? Look.AuroraEvent->AuroraColor : FLinearColor(0.35f, 1.f, 0.55f));

	ShellMID->SetScalarParameterValue(P::HazeAmount, Look.Haze);
	ShellMID->SetVectorParameterValue(P::HazeColor, Look.HazeEvent ? Look.HazeEvent->Tint : FLinearColor(1.f, 0.8f, 0.6f));

	ShellMID->SetScalarParameterValue(P::LightningFlash, CurrentFlash);
	ShellMID->SetVectorParameterValue(P::LightningDir, FLinearColor(LightningWorldDir));
	ShellMID->SetVectorParameterValue(P::LightningColor, LightningColor);

	ShellMID->SetVectorParameterValue(P::SunDir, FLinearColor(SunDirection));
	ShellMID->SetScalarParameterValue(P::SunAmount, 1.f - Look.Darkness * EclipseDepth);
	ShellMID->SetVectorParameterValue(P::PoleAxis, FLinearColor(AxisZ));
	ShellMID->SetScalarParameterValue(P::EmissiveScale, EmissiveScale);
}

void APlanetWeatherRig::ApplyLights(const FLook& Look)
{
	if (!bLightsCaptured)
	{
		return;
	}
	if (ULightComponent* SunLight = FindLight(Sun); SunLight && SunLight->Mobility == EComponentMobility::Movable)
	{
		const float Intensity = SunBaseIntensity * (1.f - Look.Darkness * EclipseDepth) * (1.f + Look.SunFlare * SunFlareBoost);
		if (!FMath::IsNearlyEqual(SunLight->Intensity, Intensity, 0.001f))
		{
			SunLight->SetIntensity(Intensity);
		}
		SunLight->SetLightColor(FMath::Lerp(SunBaseColor, SunFlareColor, FMath::Clamp(Look.SunFlare * 0.6f, 0.f, 1.f)));
	}
	if (ULightComponent* ShineLight = FindLight(PlanetShine); ShineLight && ShineLight->Mobility == EComponentMobility::Movable)
	{
		const FLinearColor HazeTint = Look.HazeEvent ? Look.HazeEvent->Tint : ShineBaseColor;
		FLinearColor Color = FMath::Lerp(ShineBaseColor, HazeTint, FMath::Clamp(Look.Haze * 0.5f, 0.f, 1.f));
		Color = FMath::Lerp(Color, LightningColor, FMath::Clamp(CurrentFlash, 0.f, 1.f));
		// The planet's night side does not reflect the sun: planet-shine dims with Darkness too.
		const float Intensity = ShineBaseIntensity * (1.f + Look.Haze * HazeShineBoost) * (1.f - Look.Darkness * 0.6f)
			+ CurrentFlash * StrikeLightIntensity;
		ShineLight->SetIntensity(Intensity);
		ShineLight->SetLightColor(Color);
	}
}

void APlanetWeatherRig::ApplyGlobalParameters(const FLook& Look)
{
	UMaterialParameterCollection* Collection = GlobalCollection;
	UWorld* World = GetWorld();
	UMaterialParameterCollectionInstance* Instance = (Collection && World) ? World->GetParameterCollectionInstance(Collection) : nullptr;
	if (!Instance)
	{
		return;
	}
	// SetScalarParameterValue returns false (without logging) when the collection lacks a parameter.
	Instance->SetScalarParameterValue(TEXT("WeatherInterference"), Look.Interference);
	Instance->SetScalarParameterValue(TEXT("WeatherLightningFlash"), CurrentFlash);
	Instance->SetScalarParameterValue(TEXT("WeatherDarkness"), Look.Darkness);
	Instance->SetScalarParameterValue(TEXT("WeatherStorm"), Look.Storm);
	Instance->SetScalarParameterValue(TEXT("WeatherAurora"), Look.Aurora);
	Instance->SetScalarParameterValue(TEXT("WeatherSunFlare"), Look.SunFlare);
}

// ---------------------------------------------------------------------------------------------
// Lightning
// ---------------------------------------------------------------------------------------------

void APlanetWeatherRig::HandleStrike(const FPlanetWeatherStrike& Strike)
{
	AddStrike(Strike.LocalDirection, Strike.Strength, Strike.Color);
}

void APlanetWeatherRig::AddStrike(const FVector& LocalDirection, float Strength, const FLinearColor& Color)
{
	LightningWorldDir = LocalToWorldDirection(LocalDirection);
	LightningColor = Color;
	// Real lightning flickers: 1 to 3 strokes within half a second.
	const double Time = GetTimeNow();
	const int32 Strokes = PlayerComfort::GetFlashScale() < 1.f ? 1 : FMath::RandRange(1, 3);
	for (int32 Index = 0; Index < Strokes; ++Index)
	{
		FFlashPulse Pulse;
		Pulse.Time = Time + (Index == 0 ? 0.0 : FMath::FRandRange(0.06f, 0.45f));
		Pulse.Strength = Strength * (Index == 0 ? 1.f : FMath::FRandRange(0.4f, 0.9f));
		Pulses.Add(Pulse);
	}
}

void APlanetWeatherRig::UpdateFlash()
{
	const double Time = GetTimeNow();
	float Flash = 0.f;
	for (int32 Index = Pulses.Num() - 1; Index >= 0; --Index)
	{
		const double Age = Time - Pulses[Index].Time;
		if (Age > 1.0)
		{
			Pulses.RemoveAtSwap(Index);
			continue;
		}
		if (Age >= 0.0)
		{
			Flash = FMath::Max(Flash, Pulses[Index].Strength * FMath::Exp(-static_cast<float>(Age) * PlanetWeatherRigPrivate::FlashDecay));
		}
	}
	CurrentFlash = PlayerComfort::SoftenFlash(Flash, 0.f);
}

// ---------------------------------------------------------------------------------------------
// Visual actors
// ---------------------------------------------------------------------------------------------

void APlanetWeatherRig::SyncVisualActors()
{
	const UPlanetWeatherSubsystem* Subsystem = Weather.Get();
	UWorld* World = GetWorld();
	if (!Subsystem || !World)
	{
		return;
	}
	TSet<FGuid> Running;
	for (const FPlanetWeatherActiveEvent& Event : Subsystem->GetEvents())
	{
		if (!Event.Definition || Event.Definition->VisualActorClass.IsNull()
			|| Event.Phase == EPlanetWeatherPhase::Forecast || Event.Phase == EPlanetWeatherPhase::Over)
		{
			continue;
		}
		Running.Add(Event.Id);
		if (VisualActors.Contains(Event.Id))
		{
			continue;
		}
		UClass* Class = Event.Definition->VisualActorClass.LoadSynchronous();
		const UStaticMeshComponent* PlanetMesh = FindPlanetMesh();
		if (!Class)
		{
			continue;
		}
		FActorSpawnParameters Params;
		Params.Owner = this;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FTransform At = PlanetMesh ? FTransform(FRotationMatrix::MakeFromXZ(AxisX, AxisZ).ToQuat(), PlanetMesh->Bounds.Origin) : GetActorTransform();
		if (AActor* Spawned = World->SpawnActor<AActor>(Class, At, Params))
		{
			Spawned->Tags.Add(FName(*Event.Id.ToString()));
			VisualActors.Add(Event.Id, Spawned);
		}
	}
	for (auto It = VisualActors.CreateIterator(); It; ++It)
	{
		if (!Running.Contains(It.Key()))
		{
			if (It.Value())
			{
				It.Value()->Destroy();
			}
			It.RemoveCurrent();
		}
	}
}
