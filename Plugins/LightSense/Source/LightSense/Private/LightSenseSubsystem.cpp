#include "LightSenseSubsystem.h"
#include "LightSenseModule.h"
#include "LightSenseSettings.h"

#include "CollisionQueryParams.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/LightComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "UObject/UObjectIterator.h"

namespace LightSense
{
	/** Candelas per unit of Intensity, the way the engine converts light units.
	 *  CosHalfCone = -1 for a full sphere (point light). */
	static float CandelasPerUnit(ELightUnits Units, float CosHalfCone)
	{
		switch (Units)
		{
		case ELightUnits::Candelas:
			return 1.0f;
		case ELightUnits::Lumens:
		{
			const float SolidAngle = 2.0f * PI * (1.0f - FMath::Clamp(CosHalfCone, -1.0f, 1.0f - UE_KINDA_SMALL_NUMBER));
			return 1.0f / SolidAngle;
		}
		case ELightUnits::Unitless:
			// Engine: 1 candela = 625 unitless (16 / 100 / 100).
			return 16.0f / 10000.0f;
		default:
			// EV and later units are handled by the caller or treated as candelas.
			return 1.0f;
		}
	}

	/** Intensity of a local light in candelas. */
	static float GetCandelas(const ULocalLightComponent* Light, float CosHalfCone)
	{
		if (Light->IntensityUnits == ELightUnits::EV)
		{
			// EV100 to luminance: 2^(EV - 3).
			return FMath::Pow(2.0f, Light->Intensity - 3.0f);
		}
		return Light->Intensity * CandelasPerUnit(Light->IntensityUnits, CosHalfCone);
	}

	/** Engine-like distance window: (1 - (d/R)^4)^2. */
	static float DistanceWindow(float DistanceSq, float Radius)
	{
		if (Radius <= KINDA_SMALL_NUMBER)
		{
			return 0.0f;
		}
		const float Ratio2 = DistanceSq / FMath::Square(Radius);
		const float Ratio4 = Ratio2 * Ratio2;
		return FMath::Square(FMath::Clamp(1.0f - Ratio4, 0.0f, 1.0f));
	}
}

ULightSenseSubsystem* ULightSenseSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<ULightSenseSubsystem>() : nullptr;
}

bool ULightSenseSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void ULightSenseSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	RescanLights();

	const ULightSenseSettings* Settings = ULightSenseSettings::Get();
	if (Settings->bAutoRegisterWorldLights)
	{
		InWorld.GetTimerManager().SetTimer(RescanTimer, this, &ULightSenseSubsystem::RescanLights, Settings->RescanInterval, true);
	}
}

void ULightSenseSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RescanTimer);
	}
	Lights.Reset();
	ManualLights.Reset();
	Super::Deinitialize();
}

void ULightSenseSubsystem::RegisterLight(ULightComponent* Light)
{
	if (!Light)
	{
		return;
	}
	ManualLights.Add(Light);
	Lights.AddUnique(Light);
}

void ULightSenseSubsystem::UnregisterLight(ULightComponent* Light)
{
	ManualLights.Remove(Light);
	Lights.Remove(Light);
}

void ULightSenseSubsystem::RescanLights()
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<TWeakObjectPtr<ULightComponent>> NewLights;
	NewLights.Reserve(Lights.Num() + 16);

	if (ULightSenseSettings::Get()->bAutoRegisterWorldLights)
	{
		for (TObjectIterator<ULightComponent> It(RF_ClassDefaultObject | RF_ArchetypeObject, /*bIncludeDerivedClasses*/ true, EInternalObjectFlags::Garbage); It; ++It)
		{
			ULightComponent* Light = *It;
			if (IsValid(Light) && Light->GetWorld() == World && Light->IsRegistered())
			{
				NewLights.Add(Light);
			}
		}
	}

	for (const TWeakObjectPtr<ULightComponent>& Manual : ManualLights)
	{
		if (Manual.IsValid())
		{
			NewLights.AddUnique(Manual);
		}
	}

	Lights = MoveTemp(NewLights);
}

bool ULightSenseSubsystem::IsLightUsable(const ULightComponent* Light) const
{
	if (!IsValid(Light) || !Light->IsRegistered() || !Light->bAffectsWorld || !Light->IsVisible() || Light->Intensity <= 0.0f)
	{
		return false;
	}

	const FName IgnoreTag = ULightSenseSettings::Get()->IgnoreTag;
	if (!IgnoreTag.IsNone() && Light->ComponentHasTag(IgnoreTag))
	{
		return false;
	}

	if (const AActor* Owner = Light->GetOwner())
	{
		if (Owner->IsHidden() || (!IgnoreTag.IsNone() && Owner->ActorHasTag(IgnoreTag)))
		{
			return false;
		}
	}
	return true;
}

float ULightSenseSubsystem::ComputeUnoccludedIlluminance(const ULightComponent* Light, const FVector& Location)
{
	if (!Light)
	{
		return 0.0f;
	}

	const float ColorScale = FMath::Max(Light->GetLightColor().GetLuminance(), 0.0f);

	if (Cast<UDirectionalLightComponent>(Light))
	{
		// Directional lights are in lux already.
		return Light->Intensity * ColorScale;
	}

	const ULocalLightComponent* Local = Cast<ULocalLightComponent>(Light);
	if (!Local)
	{
		return 0.0f;
	}

	const FVector LightLocation = Local->GetComponentLocation();
	const FVector ToPoint = Location - LightLocation;
	const float DistanceSq = ToPoint.SizeSquared();
	const float Radius = Local->AttenuationRadius;
	if (DistanceSq >= FMath::Square(Radius))
	{
		return 0.0f;
	}

	const float Distance = FMath::Sqrt(DistanceSq);
	const FVector Direction = Distance > KINDA_SMALL_NUMBER ? ToPoint / Distance : Local->GetForwardVector();

	float CosHalfCone = -1.0f;
	float DirectionalFactor = 1.0f;

	if (const USpotLightComponent* Spot = Cast<USpotLightComponent>(Local))
	{
		const float Outer = FMath::Clamp(Spot->OuterConeAngle, 1.0f, 89.0f);
		const float Inner = FMath::Clamp(Spot->InnerConeAngle, 0.0f, Outer);
		const float CosOuter = FMath::Cos(FMath::DegreesToRadians(Outer));
		const float CosInner = FMath::Cos(FMath::DegreesToRadians(Inner));
		const float CosAngle = FVector::DotProduct(Spot->GetForwardVector(), Direction);
		const float Alpha = FMath::Clamp((CosAngle - CosOuter) / FMath::Max(CosInner - CosOuter, 0.0001f), 0.0f, 1.0f);
		DirectionalFactor = FMath::Square(Alpha);
		CosHalfCone = CosOuter;
	}
	else if (Cast<URectLightComponent>(Local))
	{
		// Emits on one side only, roughly Lambertian.
		DirectionalFactor = FMath::Max(FVector::DotProduct(Local->GetForwardVector(), Direction), 0.0f);
		CosHalfCone = 0.0f;
	}

	if (DirectionalFactor <= 0.0f)
	{
		return 0.0f;
	}

	const float Candelas = LightSense::GetCandelas(Local, CosHalfCone);
	const float Window = LightSense::DistanceWindow(DistanceSq, Radius);

	float Falloff;
	const UPointLightComponent* Point = Cast<UPointLightComponent>(Local);
	if (Point && !Point->bUseInverseSquaredFalloff)
	{
		// Legacy exponent falloff: brightness is not physical, read it as "at one metre".
		Falloff = FMath::Pow(FMath::Clamp(1.0f - DistanceSq / FMath::Square(Radius), 0.0f, 1.0f), FMath::Max(Point->LightFalloffExponent, 0.01f));
	}
	else
	{
		// Inverse square in metres (min 25 cm so a point inside the bulb stays finite).
		const float DistanceMetresSq = FMath::Max(DistanceSq / 10000.0f, 0.0625f);
		Falloff = Window / DistanceMetresSq;
	}

	return Candelas * Falloff * DirectionalFactor * ColorScale;
}

FLightSenseSample ULightSenseSubsystem::SampleLocation(const FVector& Location, const TArray<const AActor*>& IgnoredActors) const
{
	const ULightSenseSettings* Settings = ULightSenseSettings::Get();
	FLightSenseSample Result;
	Result.Illuminance = Settings->AmbientIlluminance;

	const UWorld* World = GetWorld();
	if (!World)
	{
		return Result;
	}

	struct FCandidate
	{
		const ULightComponent* Light;
		float Illuminance;
	};
	TArray<FCandidate, TInlineAllocator<32>> Candidates;

	for (const TWeakObjectPtr<ULightComponent>& Weak : Lights)
	{
		const ULightComponent* Light = Weak.Get();
		if (!IsLightUsable(Light))
		{
			continue;
		}
		if (const AActor* Owner = Light->GetOwner())
		{
			if (IgnoredActors.Contains(Owner))
			{
				continue;
			}
		}

		const float Lux = ComputeUnoccludedIlluminance(Light, Location);
		if (Lux >= Settings->MinContribution)
		{
			Candidates.Add({ Light, Lux });
		}
	}

	if (Candidates.Num() == 0)
	{
		return Result;
	}

	Candidates.Sort([](const FCandidate& A, const FCandidate& B) { return A.Illuminance > B.Illuminance; });

	FCollisionQueryParams Params(SCENE_QUERY_STAT(LightSenseOcclusion), /*bTraceComplex*/ false);
	for (const AActor* Ignored : IgnoredActors)
	{
		if (Ignored)
		{
			Params.AddIgnoredActor(Ignored);
		}
	}

	int32 TracesLeft = Settings->MaxTracesPerSample;
	float LitSum = 0.0f;

	for (const FCandidate& Candidate : Candidates)
	{
		if (LitSum >= Settings->SaturationIlluminance)
		{
			break;
		}

		bool bReaches = true;
		if (Settings->bTraceOcclusion)
		{
			if (TracesLeft <= 0)
			{
				break; // unchecked lights count as occluded
			}
			--TracesLeft;

			FVector TraceEnd;
			if (Cast<UDirectionalLightComponent>(Candidate.Light))
			{
				TraceEnd = Location - Candidate.Light->GetDirection() * Settings->DirectionalTraceLength;
			}
			else
			{
				const FVector LightLocation = Candidate.Light->GetComponentLocation();
				const FVector ToLight = LightLocation - Location;
				const float Length = ToLight.Size();
				TraceEnd = Length > Settings->TraceEndOffset ? Location + ToLight * ((Length - Settings->TraceEndOffset) / Length) : Location;
			}

			FCollisionQueryParams LightParams = Params;
			if (const AActor* LightOwner = Candidate.Light->GetOwner())
			{
				LightParams.AddIgnoredActor(LightOwner);
			}
			bReaches = !World->LineTraceTestByChannel(Location, TraceEnd, Settings->OcclusionChannel, LightParams);
		}

		if (bReaches)
		{
			LitSum += Candidate.Illuminance;
			++Result.ContributingLights;
			if (Candidate.Illuminance > Result.DominantIlluminance)
			{
				Result.DominantIlluminance = Candidate.Illuminance;
				Result.DominantLight = const_cast<ULightComponent*>(Candidate.Light);
			}
		}
	}

	Result.Illuminance += LitSum;
	return Result;
}

FLightSenseSample ULightSenseSubsystem::SampleLightAt(FVector Location, const TArray<AActor*>& IgnoredActors) const
{
	TArray<const AActor*> Ignored;
	Ignored.Reserve(IgnoredActors.Num());
	for (AActor* Actor : IgnoredActors)
	{
		Ignored.Add(Actor);
	}
	return SampleLocation(Location, Ignored);
}

float ULightSenseSubsystem::GetIlluminanceAt(FVector Location) const
{
	return SampleLocation(Location, TArray<const AActor*>()).Illuminance;
}

bool ULightSenseSubsystem::IsLocationDark(FVector Location, float Threshold) const
{
	const float Limit = Threshold >= 0.0f ? Threshold : ULightSenseSettings::Get()->DarkThreshold;
	return GetIlluminanceAt(Location) < Limit;
}

void ULightSenseSubsystem::GetLocalLightsNear(FVector Location, float Radius, TArray<ULightComponent*>& OutLights) const
{
	OutLights.Reset();
	for (const TWeakObjectPtr<ULightComponent>& Weak : Lights)
	{
		ULightComponent* Light = Weak.Get();
		const ULocalLightComponent* Local = Cast<ULocalLightComponent>(Light);
		if (!Local || !IsValid(Local))
		{
			continue;
		}
		const float Reach = Radius + Local->AttenuationRadius;
		if (FVector::DistSquared(Local->GetComponentLocation(), Location) <= FMath::Square(Reach))
		{
			OutLights.Add(Light);
		}
	}
}
