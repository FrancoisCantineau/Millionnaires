#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ApexGlowComponent.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;

/**
 * The light of the apex creature: a cold glow from inside its body, breathing slowly, brighter as it
 * feeds, going out when it leaves. With BodyMaterial set (unlit, white hot), any mesh becomes a
 * silhouette of light: a temporary model works. Added to the pawn at spawn if it has none.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class APEXCREATURE_API UApexGlowComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UApexGlowComponent();

	/** Intensity when it arrives, and when it is full. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glow")
	FVector2D Intensity = FVector2D(1500.f, 6000.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glow", meta = (ClampMin = "0.0"))
	float Radius = 1400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glow")
	FLinearColor Color = FLinearColor(0.75f, 0.9f, 1.f);

	/** Height of the light above the middle of the pawn (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glow")
	float Height = 30.f;

	/** Seconds of one breath, and how deep it is (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glow", meta = (ClampMin = "0.1"))
	float BreathSeconds = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glow", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BreathDepth = 0.35f;

	/** Put on every mesh of the pawn. Empty = its own materials stay. Scalar parameter "Glow" follows the light. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glow")
	TSoftObjectPtr<UMaterialInterface> BodyMaterial;

	/** Goes out over Seconds. */
	UFUNCTION(BlueprintCallable, Category = "Glow")
	void FadeOut(float Seconds);

	/** 0..1, what the light is doing now: breathing, stronger when fed, 0 once gone out (its hum follows it). */
	UFUNCTION(BlueprintPure, Category = "Glow")
	float GetGlow01() const { return Glow01; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> BodyMaterials;

	/** 0..1, rises at spawn, falls when leaving. */
	float Alpha = 0.f;
	float AlphaPerSecond = 0.5f;
	float BreathTime = 0.f;
	float Glow01 = 0.f;
};
