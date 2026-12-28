#include "RepairPoint.h"

#include "RepairPointComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

ARepairPoint::ARepairPoint()
{
	// Only ticks to blink, while broken.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;

	Repair = CreateDefaultSubobject<URepairPointComponent>(TEXT("Repair"));
	Repair->SetupAttachment(RootComponent);
	Repair->SetRelativeLocation(FVector(0.f, 0.f, 60.f));

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(RootComponent);
	StatusLight->SetRelativeLocation(FVector(30.f, 0.f, 150.f));
	StatusLight->SetIntensity(LightIntensity);
	StatusLight->SetAttenuationRadius(250.f);
	StatusLight->SetCastShadows(false);
	StatusLight->SetLightColor(FineColor);
}

void ARepairPoint::BeginPlay()
{
	// Before Super: the component's own BeginPlay may already break it.
	Repair->OnBrokenChanged.AddDynamic(this, &ARepairPoint::HandleBrokenChanged);
	Repair->OnRepairProgress.AddDynamic(this, &ARepairPoint::HandleProgress);
	Super::BeginPlay();
	RefreshLight();
}

void ARepairPoint::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Phase = FMath::Frac(GetWorld()->GetTimeSeconds() * FMath::Max(0.f, BlinkRate));
	StatusLight->SetIntensity(Phase < 0.5f || BlinkRate <= 0.f ? LightIntensity : 0.f);
}

void ARepairPoint::HandleBrokenChanged(bool /*bBroken*/)
{
	RefreshLight();
}

void ARepairPoint::HandleProgress(bool bRepairing, float /*Progress01*/)
{
	// Called every frame while working: only the start and the end change the light.
	if (bRepairing == IsActorTickEnabled() || !bRepairing)
	{
		RefreshLight();
	}
}

void ARepairPoint::RefreshLight()
{
	const bool bWorking = Repair->IsRepairing();
	const bool bBlink = Repair->IsBroken() && !bWorking;
	SetActorTickEnabled(bBlink);
	StatusLight->SetIntensity(LightIntensity);
	StatusLight->SetLightColor(bWorking ? WorkingColor : (Repair->IsBroken() ? BrokenColor : FineColor));
}
