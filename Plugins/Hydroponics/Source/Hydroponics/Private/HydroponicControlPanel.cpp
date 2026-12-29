#include "HydroponicControlPanel.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HydroponicsSettings.h"
#include "HydroponicsSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AISense_Hearing.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "HydroponicControlPanel"

AHydroponicControlPanel::AHydroponicControlPanel()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(RootComponent);
	StatusLight->SetRelativeLocation(FVector(30.f, 0.f, 120.f));
	StatusLight->SetMobility(EComponentMobility::Movable);
	StatusLight->SetIntensity(15.f);
	StatusLight->SetAttenuationRadius(200.f);
	StatusLight->SetCastShadows(false);
}

void AHydroponicControlPanel::BeginPlay()
{
	Super::BeginPlay();
	if (UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(this))
	{
		Farms->OnFarmChanged.AddDynamic(this, &AHydroponicControlPanel::HandleFarmChanged);
	}
	RefreshLight();
}

void AHydroponicControlPanel::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopStart();
	if (UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(this))
	{
		Farms->OnFarmChanged.RemoveDynamic(this, &AHydroponicControlPanel::HandleFarmChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void AHydroponicControlPanel::HandleFarmChanged(FGameplayTag ChangedZone)
{
	if (Zone.MatchesTag(ChangedZone))
	{
		RefreshLight();
	}
}

void AHydroponicControlPanel::RefreshLight()
{
	const UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(this);
	FHydroFarmReport Report;
	const bool bKnown = Farms && Farms->GetReport(Zone, Report);
	const bool bTrouble = !bKnown || !Report.bRunning || Report.Dead > 0
		|| Farms->HasTrouble(Zone, EHydroTrouble::Light) || Farms->HasTrouble(Zone, EHydroTrouble::Water)
		|| Farms->HasTrouble(Zone, EHydroTrouble::Nutrients) || Farms->HasTrouble(Zone, EHydroTrouble::Infestation);
	StatusLight->SetLightColor(IsStarting() ? FLinearColor(1.f, 0.55f, 0.05f) : (bTrouble ? FLinearColor(1.f, 0.05f, 0.f) : FLinearColor(0.1f, 1.f, 0.2f)));
}

void AHydroponicControlPanel::Play(USoundBase* Sound) const
{
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
	}
}

void AHydroponicControlPanel::Interact_Implementation(AActor* Interactor)
{
	UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(this);
	FHydroFarm Farm;
	if (!Farms || !Farms->GetFarm(Zone, Farm) || IsStarting())
	{
		return;
	}
	if (!Farm.bRunning)
	{
		if (!Farms->CanStart(Zone))
		{
			Play(DeniedSound);
			return;
		}
		Starter = Interactor;
		Play(StartSound);
		SecondsLeft = FMath::Max(0.1f, StartSeconds);
		RefreshLight();
		GetWorldTimerManager().SetTimer(StartTimer, this, &AHydroponicControlPanel::TickStart, FMath::Min(NoiseStep, SecondsLeft), /*bLoop*/ true, 0.1f);
		return;
	}
	if (Farms->FeedFromWorker(Zone, Interactor) > 0.f)
	{
		Play(PourSound);
		return;
	}
	const TArray<FHydroCrop>& Crops = UHydroponicsSettings::Get()->Crops;
	const int32 Current = Crops.IndexOfByPredicate([&Farm](const FHydroCrop& Crop) { return Crop.Id == Farm.NextCrop; });
	if (Crops.Num() > 1)
	{
		Farms->SetNextCrop(Zone, Crops[(Current + 1) % Crops.Num()].Id);
		Play(SelectSound);
	}
}

void AHydroponicControlPanel::TickStart()
{
	UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(this);
	if (!Farms || !Farms->CanStart(Zone))
	{
		// The power went out meanwhile, or somebody else did it.
		StopStart();
		RefreshLight();
		return;
	}
	if (StartLoudness > 0.f)
	{
		UAISense_Hearing::ReportNoiseEvent(this, GetActorLocation(), StartLoudness, Cast<APawn>(Starter.Get()), 0.f, TEXT("Pumps"));
	}
	SecondsLeft -= FMath::Min(NoiseStep, FMath::Max(0.1f, StartSeconds));
	if (SecondsLeft <= 0.f)
	{
		StopStart();
		Farms->StartFarm(Zone, Starter.Get());
		RefreshLight();
	}
}

void AHydroponicControlPanel::StopStart()
{
	SecondsLeft = 0.f;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StartTimer);
	}
}

FText AHydroponicControlPanel::GetInteractionDisplayName_Implementation() const
{
	const UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(this);
	FHydroFarmReport Report;
	FHydroFarm Farm;
	if (!Farms || !Farms->GetReport(Zone, Report) || !Farms->GetFarm(Zone, Farm))
	{
		return FText::GetEmpty();
	}
	if (IsStarting())
	{
		return GameText::Get(TEXT("Hydroponics.Prompt.Starting"), LOCTEXT("Starting", "The pumps are coming back..."));
	}
	if (!Report.bRunning)
	{
		return Report.bPowered ? GameText::Get(TEXT("Hydroponics.Prompt.Start"), LOCTEXT("Start", "Restart the pumps and lights (loud)"))
			: GameText::Get(TEXT("Hydroponics.Prompt.NoPower"), LOCTEXT("NoPower", "Dead: no power here"));
	}
	const FText Levels = FText::Format(GameText::Get(TEXT("Hydroponics.Prompt.Levels"), LOCTEXT("Levels", "Water {0} %, nutrients {1} %")),
		FText::AsNumber(FMath::RoundToInt(Report.Water01 * 100.f)), FText::AsNumber(FMath::RoundToInt(Report.Nutrients01 * 100.f)));
	return FText::Format(GameText::Get(TEXT("Hydroponics.Prompt.Panel"), LOCTEXT("Panel", "{0}. Next crop: {1} (pour compost, or change)")), Levels,
		UHydroponicsSubsystem::GetCropName(Farm.NextCrop));
}

#undef LOCTEXT_NAMESPACE
