#include "LightSenseComponent.h"
#include "LightSenseSettings.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Components/LightComponent.h"

static TAutoConsoleVariable<int32> CVarLightSenseDebug(
	TEXT("lightsense.Debug"),
	0,
	TEXT("1: draws the light measured by every Light Sense component (lux) and its dominant light."),
	ECVF_Cheat);

ULightSenseComponent::ULightSenseComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void ULightSenseComponent::BeginPlay()
{
	Super::BeginPlay();
	SetComponentTickInterval(UpdateInterval);
	UpdateNow();
}

void ULightSenseComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!FMath::IsNearlyEqual(GetComponentTickInterval(), UpdateInterval))
	{
		SetComponentTickInterval(UpdateInterval);
	}

	const FLightSenseSample Sample = Measure();
	LastSample = Sample;

	const bool bWasLit = bIsLit;
	if (!bIsLit)
	{
		bIsLit = Sample.Illuminance >= GetLitThreshold();
	}
	else if (Sample.Illuminance < GetDarkThreshold())
	{
		DarkTime += DeltaTime;
		bIsLit = DarkTime < DarkConfirmTime;
	}
	else
	{
		DarkTime = 0.0f;
	}

	if (bWasLit != bIsLit)
	{
		DarkTime = 0.0f;
		OnLightStateChanged.Broadcast(bIsLit, Sample.Illuminance);
	}

#if ENABLE_DRAW_DEBUG
	if (CVarLightSenseDebug.GetValueOnGameThread() > 0)
	{
		if (const AActor* Owner = GetOwner())
		{
			const FVector Top = Owner->GetActorLocation() + FVector(0.0f, 0.0f, 120.0f);
			DrawDebugString(GetWorld(), Top, FString::Printf(TEXT("%.2f lux %s"), Sample.Illuminance, bIsLit ? TEXT("LIT") : TEXT("dark")),
				nullptr, bIsLit ? FColor::Yellow : FColor::Cyan, FMath::Max(UpdateInterval, 0.05f), false, 1.2f);
			if (Sample.DominantLight)
			{
				DrawDebugLine(GetWorld(), Owner->GetActorLocation(), Sample.DominantLight->GetComponentLocation(), FColor::Yellow, false, FMath::Max(UpdateInterval, 0.05f));
			}
		}
	}
#endif
}

void ULightSenseComponent::UpdateNow()
{
	LastSample = Measure();
	const bool bWasLit = bIsLit;
	bIsLit = LastSample.Illuminance >= (bIsLit ? GetDarkThreshold() : GetLitThreshold());
	DarkTime = 0.0f;
	if (bWasLit != bIsLit)
	{
		OnLightStateChanged.Broadcast(bIsLit, LastSample.Illuminance);
	}
}

void ULightSenseComponent::GetSamplePoints(TArray<FVector>& OutPoints) const
{
	OutPoints.Reset();
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	if (bSampleBounds)
	{
		FVector Origin;
		FVector Extent;
		Owner->GetActorBounds(/*bOnlyCollidingComponents*/ true, Origin, Extent);
		if (Extent.IsNearlyZero())
		{
			Origin = Owner->GetActorLocation();
		}
		OutPoints.Add(Origin);
		OutPoints.Add(Origin + FVector(0.0f, 0.0f, Extent.Z * 0.8f));
	}

	const FTransform& Transform = Owner->GetActorTransform();
	for (const FVector& Offset : SampleOffsets)
	{
		OutPoints.Add(Transform.TransformPosition(Offset));
	}

	if (OutPoints.Num() == 0)
	{
		OutPoints.Add(Owner->GetActorLocation());
	}
}

FLightSenseSample ULightSenseComponent::Measure() const
{
	FLightSenseSample Result;
	const ULightSenseSubsystem* LightSense = ULightSenseSubsystem::Get(this);
	if (!LightSense)
	{
		return Result;
	}

	TArray<FVector> Points;
	GetSamplePoints(Points);

	const TArray<const AActor*> Ignored = { GetOwner() };
	float Sum = 0.0f;
	float Brightest = 0.0f;
	for (const FVector& Point : Points)
	{
		const FLightSenseSample Sample = LightSense->SampleLocation(Point, Ignored);
		Sum += Sample.Illuminance;
		Brightest = FMath::Max(Brightest, Sample.Illuminance);
		if (Sample.DominantIlluminance > Result.DominantIlluminance)
		{
			Result.DominantLight = Sample.DominantLight;
			Result.DominantIlluminance = Sample.DominantIlluminance;
		}
		Result.ContributingLights = FMath::Max(Result.ContributingLights, Sample.ContributingLights);
	}

	Result.Illuminance = (Combine == ELightSenseCombine::Average && Points.Num() > 0) ? Sum / Points.Num() : Brightest;
	return Result;
}

float ULightSenseComponent::GetLitThreshold() const
{
	return LitThreshold >= 0.0f ? LitThreshold : ULightSenseSettings::Get()->LitThreshold;
}

float ULightSenseComponent::GetDarkThreshold() const
{
	const float Dark = DarkThreshold >= 0.0f ? DarkThreshold : ULightSenseSettings::Get()->DarkThreshold;
	return FMath::Min(Dark, GetLitThreshold());
}
