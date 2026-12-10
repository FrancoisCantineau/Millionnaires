#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LightSenseSubsystem.h"
#include "LightSenseLibrary.generated.h"

/** Blueprint shortcuts to the Light Sense subsystem of the world. */
UCLASS()
class LIGHTSENSE_API ULightSenseLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Lux reaching Location. IgnoredActor (e.g. the asking actor) neither blocks nor emits. */
	UFUNCTION(BlueprintCallable, Category = "Light Sense", meta = (WorldContext = "WorldContextObject"))
	static float GetIlluminanceAt(const UObject* WorldContextObject, FVector Location, AActor* IgnoredActor = nullptr);

	/** True if Location receives less than Threshold lux (negative = project DarkThreshold). */
	UFUNCTION(BlueprintCallable, Category = "Light Sense", meta = (WorldContext = "WorldContextObject"))
	static bool IsLocationDark(const UObject* WorldContextObject, FVector Location, float Threshold = -1.0f, AActor* IgnoredActor = nullptr);

	/** Lux reaching an actor: brightest of its bounds centre and top. */
	UFUNCTION(BlueprintCallable, Category = "Light Sense", meta = (WorldContext = "WorldContextObject"))
	static float GetActorIlluminance(const UObject* WorldContextObject, AActor* Actor);
};
