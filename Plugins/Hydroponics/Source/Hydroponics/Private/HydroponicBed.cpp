#include "HydroponicBed.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HydroponicsSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "HydroponicBed"

AHydroponicBed::AHydroponicBed()
{
	PrimaryActorTick.bCanEverTick = false;

	Tray = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Tray"));
	RootComponent = Tray;

	Plants = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plants"));
	Plants->SetupAttachment(RootComponent);
	Plants->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// The plants change size: a baked light would be wrong.
	Plants->SetMobility(EComponentMobility::Movable);

	GrowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GrowLight"));
	GrowLight->SetupAttachment(RootComponent);
	GrowLight->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	GrowLight->SetMobility(EComponentMobility::Movable);
	GrowLight->SetIntensity(LightIntensity);
	GrowLight->SetAttenuationRadius(260.f);
	GrowLight->SetCastShadows(false);
	GrowLight->SetLightColor(LightColor);
}

void AHydroponicBed::BeginPlay()
{
	Super::BeginPlay();
	RipeScale = Plants->GetRelativeScale3D();
	DefaultMesh = Plants->GetStaticMesh();
	GrowLight->SetLightColor(LightColor);
	if (UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(this))
	{
		Farms->OnFarmChanged.AddDynamic(this, &AHydroponicBed::HandleFarmChanged);
	}
	Refresh();
}

void AHydroponicBed::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(this))
	{
		Farms->OnFarmChanged.RemoveDynamic(this, &AHydroponicBed::HandleFarmChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void AHydroponicBed::HandleFarmChanged(FGameplayTag ChangedZone)
{
	if (Zone.MatchesTag(ChangedZone))
	{
		Refresh();
	}
}

void AHydroponicBed::Refresh()
{
	const UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(this);
	FHydroBed Bed;
	FHydroFarmReport Report;
	const bool bKnown = Farms && Farms->GetBed(Zone, BedIndex, Bed) && Farms->GetReport(Zone, Report);
	const bool bLit = bKnown && Report.bRunning && Report.bPowered;

	GrowLight->SetIntensity(bLit ? LightIntensity : 0.f);
	const bool bPlants = bKnown && Bed.State != EHydroBedState::Empty;
	Plants->SetVisibility(bPlants);
	if (bPlants)
	{
		const bool bDead = Bed.State == EHydroBedState::Dead;
		const TObjectPtr<UStaticMesh>* CropMesh = CropMeshes.Find(Bed.Crop);
		UStaticMesh* Wanted = bDead && DeadMesh ? DeadMesh.Get() : (CropMesh && *CropMesh ? CropMesh->Get() : DefaultMesh.Get());
		if (Plants->GetStaticMesh() != Wanted)
		{
			Plants->SetStaticMesh(Wanted);
		}
		// Seedlings are already visible; sick plants hang low.
		const float Size = FMath::Lerp(0.15f, 1.f, Bed.Growth01);
		const float Height = bDead ? (DeadMesh ? 1.f : 0.25f) : FMath::Lerp(0.5f, 1.f, Bed.Health01);
		Plants->SetRelativeScale3D(RipeScale * FVector(Size, Size, Size * Height));
	}
	OnBedShown(Bed, bLit);
}

void AHydroponicBed::Interact_Implementation(AActor* Interactor)
{
	UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(this);
	FHydroBed Bed;
	if (!Farms || !Farms->GetBed(Zone, BedIndex, Bed))
	{
		return;
	}
	if (Bed.State == EHydroBedState::Ripe)
	{
		Farms->Harvest(Zone, BedIndex, Interactor);
	}
	else if (Bed.State == EHydroBedState::Dead)
	{
		Farms->ClearBed(Zone, BedIndex, Interactor);
	}
}

FText AHydroponicBed::GetInteractionDisplayName_Implementation() const
{
	const UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(this);
	FHydroBed Bed;
	FHydroFarmReport Report;
	if (!Farms || !Farms->GetBed(Zone, BedIndex, Bed) || !Farms->GetReport(Zone, Report))
	{
		return FText::GetEmpty();
	}
	const FText Crop = UHydroponicsSubsystem::GetCropName(Bed.Crop);
	switch (Bed.State)
	{
	case EHydroBedState::Ripe:
		return FText::Format(GameText::Get(TEXT("Hydroponics.Prompt.Harvest"), LOCTEXT("Harvest", "Harvest: {0} (x{1})")), Crop,
			FText::AsNumber(FMath::Max(1, FMath::RoundToInt(Bed.Units))));
	case EHydroBedState::Dead:
		return GameText::Get(TEXT("Hydroponics.Prompt.Clear"), LOCTEXT("Clear", "Clear the dead plants"));
	case EHydroBedState::Growing:
	{
		// What is wrong first: it is the only thing to act on.
		if (Farms->HasTrouble(Zone, EHydroTrouble::Light))
		{
			return FText::Format(GameText::Get(TEXT("Hydroponics.Prompt.Dark"), LOCTEXT("Dark", "{0}: no light, no power")), Crop);
		}
		if (Report.Water01 <= 0.05f)
		{
			return FText::Format(GameText::Get(TEXT("Hydroponics.Prompt.Dry"), LOCTEXT("Dry", "{0}: the roots are dry")), Crop);
		}
		if (Farms->HasTrouble(Zone, EHydroTrouble::Infestation))
		{
			return FText::Format(GameText::Get(TEXT("Hydroponics.Prompt.Infested"), LOCTEXT("Infested", "{0}: something else grows here")), Crop);
		}
		return FText::Format(GameText::Get(TEXT("Hydroponics.Prompt.Growing"), LOCTEXT("Growing", "{0}: {1} %")), Crop,
			FText::AsNumber(FMath::FloorToInt(Bed.Growth01 * 100.f)));
	}
	default:
		return GameText::Get(TEXT("Hydroponics.Prompt.Empty"), LOCTEXT("Empty", "Empty tray"));
	}
}

#undef LOCTEXT_NAMESPACE
