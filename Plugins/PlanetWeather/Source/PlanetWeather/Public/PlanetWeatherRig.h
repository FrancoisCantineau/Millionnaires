#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PlanetWeatherSubsystem.h"
#include "PlanetWeatherRig.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class ULightComponent;
class UMaterialParameterCollection;
class UPlanetWeatherEventDefinition;

UENUM(BlueprintType)
enum class EPlanetShellFit : uint8
{
	/** Pole = the mesh's thinnest axis (rings stick out on the others), equator = pole / (1 - Oblateness). */
	Oblate,
	/** A sphere as big as the mesh's thinnest axis. */
	Sphere,
	/** ManualRadius (world cm) around the mesh's bounds centre. */
	Manual
};

/**
 * Makes the weather visible. Place one in a level that shows the planet, pick the planet actor,
 * the sun and the planet-shine lights (Movable). In game it:
 *  - draws a translucent shell just above the planet mesh (the planet's own material is never
 *    touched) and feeds its material: storm head and band, lightning flashes on the night side,
 *    aurorae at the poles, a colour veil (parameters listed in the README);
 *  - dims the sun during Darkness (eclipse), whitens it during SunFlare;
 *  - flashes the planet-shine light at each strike (lightning seen through the windows), tints it with the veil;
 *  - writes the optional global parameter collection (windows, screens);
 *  - spawns the events' VisualActorClass on the planet while they run.
 * In the editor, Preview shows the shell without playing (tune the look there).
 */
UCLASS(Blueprintable, meta = (DisplayName = "Planet Weather Rig"))
class PLANETWEATHER_API APlanetWeatherRig : public AActor
{
	GENERATED_BODY()

public:
	APlanetWeatherRig();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool ShouldTickIfViewportsOnly() const override { return bPreviewInEditor; }

	// ---- Scene ----

	/** The planet (its biggest static mesh is used). Empty = the first actor tagged PlanetTag. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Planet Weather")
	TObjectPtr<AActor> Planet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet Weather")
	FName PlanetTag = TEXT("PlanetWeather.Planet");

	/** The sun (an actor with a light component, Movable). Optional. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Planet Weather")
	TObjectPtr<AActor> Sun;

	/** Light coming from the planet (planet-shine). Flashes at strikes. Optional. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Planet Weather")
	TObjectPtr<AActor> PlanetShine;

	// ---- Shell ----

	/** Empty = Project Settings > Planet Weather > Shell Material. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet Weather|Shell")
	TObjectPtr<UMaterialInterface> ShellMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet Weather|Shell")
	EPlanetShellFit Fit = EPlanetShellFit::Oblate;

	/** Saturn 0.098, Jupiter 0.065, Earth 0.003. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet Weather|Shell", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float Oblateness = 0.098f;

	/** Shell size over the fitted planet (1.01 = 1 % above the surface). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet Weather|Shell", meta = (ClampMin = "1.0", ClampMax = "1.5"))
	float ShellMargin = 1.012f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet Weather|Shell", meta = (EditCondition = "Fit == EPlanetShellFit::Manual"))
	float ManualRadius = 100000.f;

	/** Overall brightness of the shell (match the exposure of the level). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet Weather|Shell", meta = (ClampMin = "0.0"))
	float EmissiveScale = 4.f;

	// ---- Lights ----

	/** How much of the sun is gone at full Darkness. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet Weather|Lights", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EclipseDepth = 0.97f;

	/** Extra sun at full SunFlare (1.5 = 2.5 x). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet Weather|Lights", meta = (ClampMin = "0.0"))
	float SunFlareBoost = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet Weather|Lights")
	FLinearColor SunFlareColor = FLinearColor(0.85f, 0.92f, 1.f);

	/** Intensity added to the planet-shine light by a full strike (its own unit: lux for a directional light). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet Weather|Lights", meta = (ClampMin = "0.0"))
	float StrikeLightIntensity = 3.f;

	/** Extra planet-shine at full Haze (the veil reflects more). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet Weather|Lights", meta = (ClampMin = "0.0"))
	float HazeShineBoost = 0.3f;

	// ---- Editor preview ----

	UPROPERTY(EditAnywhere, Category = "Planet Weather|Preview")
	bool bPreviewInEditor = true;

	/** Colours, site and storm size of the preview. */
	UPROPERTY(EditAnywhere, Category = "Planet Weather|Preview")
	TObjectPtr<UPlanetWeatherEventDefinition> PreviewEvent;

	UPROPERTY(EditAnywhere, Category = "Planet Weather|Preview", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PreviewStorm = 0.f;

	UPROPERTY(EditAnywhere, Category = "Planet Weather|Preview", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PreviewAurora = 0.f;

	UPROPERTY(EditAnywhere, Category = "Planet Weather|Preview", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PreviewHaze = 0.f;

	/** Strikes per second in the preview (0 = none). */
	UPROPERTY(EditAnywhere, Category = "Planet Weather|Preview", meta = (ClampMin = "0.0", ClampMax = "4.0"))
	float PreviewStrikesPerSecond = 0.f;

	/** Latitude, longitude (degrees) of the preview storm. */
	UPROPERTY(EditAnywhere, Category = "Planet Weather|Preview")
	FVector2D PreviewSite = FVector2D(35.f, 0.f);

	// ---- Reading ----

	/** World direction of a planet-frame direction (X = longitude 0, Z = pole). */
	UFUNCTION(BlueprintPure, Category = "Planet Weather")
	FVector LocalToWorldDirection(const FVector& LocalDirection) const;

	/** The shell's dynamic material (null before it is built). */
	UFUNCTION(BlueprintPure, Category = "Planet Weather")
	UMaterialInstanceDynamic* GetShellMaterial() const { return ShellMID; }

	/** Current lightning flash 0..1. */
	UFUNCTION(BlueprintPure, Category = "Planet Weather")
	float GetFlash() const { return CurrentFlash; }

	/** Rebuilds the shell around the planet (after moving or scaling it in game). */
	UFUNCTION(BlueprintCallable, Category = "Planet Weather")
	void FitShell();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Planet Weather")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Planet Weather")
	TObjectPtr<UStaticMeshComponent> Shell;

private:
	struct FFlashPulse
	{
		double Time = 0.0;
		float Strength = 0.f;
	};

	struct FLook
	{
		float Storm = 0.f;
		float Aurora = 0.f;
		float Haze = 0.f;
		float Darkness = 0.f;
		float SunFlare = 0.f;
		float Interference = 0.f;
		const UPlanetWeatherEventDefinition* StormEvent = nullptr;
		const UPlanetWeatherEventDefinition* AuroraEvent = nullptr;
		const UPlanetWeatherEventDefinition* HazeEvent = nullptr;
		FVector2D StormSite = FVector2D::ZeroVector;
	};

	AActor* ResolvePlanet() const;
	UStaticMeshComponent* FindPlanetMesh() const;
	ULightComponent* FindLight(AActor* Actor) const;
	void EnsureMaterial();
	void ApplyLook(const FLook& Look);
	void ApplyLights(const FLook& Look);
	void ApplyGlobalParameters(const FLook& Look);
	void UpdateFlash();
	void AddStrike(const FVector& LocalDirection, float Strength, const FLinearColor& Color);
	void SyncVisualActors();
	double GetTimeNow() const;

	UFUNCTION()
	void HandleStrike(const FPlanetWeatherStrike& Strike);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ShellMID;

	/** Project Settings > Planet Weather > Global Parameters, loaded at BeginPlay. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialParameterCollection> GlobalCollection;

	/** Spawned VisualActorClass per running event. */
	UPROPERTY(Transient)
	TMap<FGuid, TObjectPtr<AActor>> VisualActors;

	TWeakObjectPtr<UPlanetWeatherSubsystem> Weather;
	mutable TWeakObjectPtr<AActor> CachedPlanet;
	/** The planet's biggest mesh, found once (FindPlanetMesh runs every frame). */
	mutable TWeakObjectPtr<UStaticMeshComponent> CachedPlanetMesh;
	TArray<FFlashPulse> Pulses;
	float CurrentFlash = 0.f;
	FVector LightningWorldDir = FVector::UpVector;
	FLinearColor LightningColor = FLinearColor::White;

	/** Planet frame: X (longitude 0), Y, Z (pole) in world, set by FitShell. */
	FVector AxisX = FVector::ForwardVector;
	FVector AxisY = FVector::RightVector;
	FVector AxisZ = FVector::UpVector;
	FTransform LastPlanetTransform;

	bool bLightsCaptured = false;
	float SunBaseIntensity = 0.f;
	FLinearColor SunBaseColor = FLinearColor::White;
	float ShineBaseIntensity = 0.f;
	FLinearColor ShineBaseColor = FLinearColor::White;
	double NextPreviewStrike = 0.0;
};
