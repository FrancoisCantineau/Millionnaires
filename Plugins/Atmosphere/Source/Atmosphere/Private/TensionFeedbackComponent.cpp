#include "TensionFeedbackComponent.h"

#include "Components/PostProcessComponent.h"
#include "GameFramework/Actor.h"
#include "TensionSubsystem.h"

UTensionFeedbackComponent::UTensionFeedbackComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
}

void UTensionFeedbackComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}
	PostProcess = NewObject<UPostProcessComponent>(Owner, TEXT("TensionPostProcess"));
	PostProcess->bUnbound = true;
	PostProcess->Priority = Priority;
	PostProcess->BlendWeight = 0.f;
	PostProcess->RegisterComponent();

	FPostProcessSettings& Settings = PostProcess->Settings;
	Settings.bOverride_VignetteIntensity = true;
	Settings.bOverride_FilmGrainIntensity = true;
	Settings.bOverride_SceneFringeIntensity = true;
	Settings.bOverride_ColorSaturation = true;
}

void UTensionFeedbackComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PostProcess)
	{
		PostProcess->DestroyComponent();
		PostProcess = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UTensionFeedbackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UTensionSubsystem* Tension = UTensionSubsystem::Get(this);
	if (!PostProcess || !Tension)
	{
		return;
	}

	const float Raw = Tension->GetSmoothedTension();
	const float Normalized = FMath::Clamp((Raw - DeadZone) / FMath::Max(0.01f, 1.f - DeadZone), 0.f, 1.f);
	const float Alpha = FMath::Pow(Normalized, TensionExponent) * Strength;
	if (FMath::IsNearlyEqual(Alpha, AppliedAlpha, 0.002f))
	{
		return;
	}
	AppliedAlpha = Alpha;

	// The settings hold the full-tension look; blending by weight keeps the level's own post
	// process untouched when calm and moves smoothly towards the tense look.
	FPostProcessSettings& Settings = PostProcess->Settings;
	Settings.VignetteIntensity = MaxVignette;
	Settings.FilmGrainIntensity = MaxFilmGrain;
	Settings.SceneFringeIntensity = MaxFringe;
	Settings.ColorSaturation = FVector4(SaturationAtMax, SaturationAtMax, SaturationAtMax, 1.f);
	PostProcess->Priority = Priority;
	PostProcess->BlendWeight = Alpha;
}
