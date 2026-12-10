#include "LightSenseLibrary.h"
#include "LightSenseSettings.h"

#include "GameFramework/Actor.h"

float ULightSenseLibrary::GetIlluminanceAt(const UObject* WorldContextObject, FVector Location, AActor* IgnoredActor)
{
	const ULightSenseSubsystem* LightSense = ULightSenseSubsystem::Get(WorldContextObject);
	if (!LightSense)
	{
		return 0.0f;
	}
	TArray<const AActor*> Ignored;
	if (IgnoredActor)
	{
		Ignored.Add(IgnoredActor);
	}
	return LightSense->SampleLocation(Location, Ignored).Illuminance;
}

bool ULightSenseLibrary::IsLocationDark(const UObject* WorldContextObject, FVector Location, float Threshold, AActor* IgnoredActor)
{
	const float Limit = Threshold >= 0.0f ? Threshold : ULightSenseSettings::Get()->DarkThreshold;
	return GetIlluminanceAt(WorldContextObject, Location, IgnoredActor) < Limit;
}

float ULightSenseLibrary::GetActorIlluminance(const UObject* WorldContextObject, AActor* Actor)
{
	const ULightSenseSubsystem* LightSense = ULightSenseSubsystem::Get(WorldContextObject);
	if (!LightSense || !Actor)
	{
		return 0.0f;
	}

	FVector Origin;
	FVector Extent;
	Actor->GetActorBounds(true, Origin, Extent);
	if (Extent.IsNearlyZero())
	{
		Origin = Actor->GetActorLocation();
	}

	const TArray<const AActor*> Ignored = { Actor };
	const float Centre = LightSense->SampleLocation(Origin, Ignored).Illuminance;
	const float Top = LightSense->SampleLocation(Origin + FVector(0.0f, 0.0f, Extent.Z * 0.8f), Ignored).Illuminance;
	return FMath::Max(Centre, Top);
}
