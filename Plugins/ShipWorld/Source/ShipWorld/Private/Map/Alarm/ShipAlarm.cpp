#include "Map/Alarm/ShipAlarm.h"

#include "Comfort/PlayerComfort.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "ShipWorldTags.h"
#include "TimerManager.h"

AShipAlarm::AShipAlarm()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // ticks only while active

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	BeaconMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconMesh"));
	BeaconMesh->SetupAttachment(Root);
	BeaconMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	RotatorPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RotatorPivot"));
	RotatorPivot->SetupAttachment(Root);

	auto MakeSpot = [this](const TCHAR* Name, float Yaw)
	{
		USpotLightComponent* Spot = CreateDefaultSubobject<USpotLightComponent>(Name);
		Spot->SetupAttachment(RotatorPivot);
		Spot->SetRelativeRotation(FRotator(-10.f, Yaw, 0.f));
		Spot->SetMobility(EComponentMobility::Movable);
		Spot->SetIntensityUnits(ELightUnits::Candelas);
		Spot->SetIntensity(0.f);
		Spot->SetInnerConeAngle(8.f);
		Spot->SetOuterConeAngle(22.f);
		Spot->SetAttenuationRadius(1200.f);
		Spot->SetCastShadows(true);
		Spot->SetVisibility(false);
		return Spot;
	};
	SpotA = MakeSpot(TEXT("SpotA"), 0.f);
	SpotB = MakeSpot(TEXT("SpotB"), 180.f);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->SetMobility(EComponentMobility::Movable);
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetIntensity(0.f);
	Glow->SetAttenuationRadius(250.f);
	Glow->SetCastShadows(false);
	Glow->SetVisibility(false);

	Klaxon = CreateDefaultSubobject<UAudioComponent>(TEXT("Klaxon"));
	Klaxon->SetupAttachment(Root);
	Klaxon->bAutoActivate = false;
}

void AShipAlarm::BeginPlay()
{
	Super::BeginPlay();

	if (UIncidentManager* IM = UIncidentManager::Get(this))
	{
		IM->OnIncidentTriggered.AddUniqueDynamic(this, &AShipAlarm::HandleIncidentChanged);
		IM->OnIncidentResolved.AddUniqueDynamic(this, &AShipAlarm::HandleIncidentChanged);
		IM->OnIncidentEscalated.AddUniqueDynamic(this, &AShipAlarm::HandleIncidentChanged);
		IM->OnIncidentsRestored.AddUniqueDynamic(this, &AShipAlarm::HandleIncidentsRestored);
	}
	RefreshAlarm();
}

void AShipAlarm::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(KlaxonTimer);
	if (UIncidentManager* IM = UIncidentManager::Get(this))
	{
		IM->OnIncidentTriggered.RemoveDynamic(this, &AShipAlarm::HandleIncidentChanged);
		IM->OnIncidentResolved.RemoveDynamic(this, &AShipAlarm::HandleIncidentChanged);
		IM->OnIncidentEscalated.RemoveDynamic(this, &AShipAlarm::HandleIncidentChanged);
		IM->OnIncidentsRestored.RemoveDynamic(this, &AShipAlarm::HandleIncidentsRestored);
	}
	Super::EndPlay(EndPlayReason);
}

void AShipAlarm::HandleIncidentChanged(FShipIncident Incident)
{
	RefreshAlarm();
}

void AShipAlarm::HandleIncidentsRestored()
{
	RefreshAlarm();
}

bool AShipAlarm::Counts(const FShipIncident& Incident) const
{
	if (Incident.Severity < MinSeverity)
	{
		return false;
	}
	if (Incident.Definition ? !Incident.Definition->bTriggersAlarm : !bReactToIncidentsWithoutDefinition)
	{
		return false;
	}
	if (!IncidentFilter.IsEmpty() && !Incident.IncidentTag.MatchesAny(IncidentFilter))
	{
		return false;
	}
	return UIncidentManager::DoesIncidentAffect(Incident, FGameplayTag(), Zone, Floor);
}

void AShipAlarm::RefreshAlarm()
{
	const UIncidentManager* IM = UIncidentManager::Get(this);
	if (!IM)
	{
		return;
	}

	bool bAny = false;
	EShipIncidentSeverity Worst = EShipIncidentSeverity::Minor;
	for (const FShipIncident& Incident : IM->GetActiveIncidents())
	{
		if (Counts(Incident))
		{
			Worst = bAny ? FMath::Max(Worst, Incident.Severity) : Incident.Severity;
			bAny = true;
		}
	}

	// A mains-powered alarm dies with its zone.
	if (bAny && !bBatteryBacked && IM->IsPowerCut(Zone, Floor))
	{
		bAny = false;
	}

	if (!bAny)
	{
		StopAlarm();
	}
	else if (!bActive)
	{
		StartAlarm(Worst);
	}
	else if (Worst != CurrentSeverity)
	{
		const bool bWorse = Worst > CurrentSeverity;
		CurrentSeverity = Worst;
		ApplyLook(Worst);
		if (bWorse)
		{
			StartKlaxon(Worst); // getting worse sounds again, even if silenced
		}
		OnAlarmSeverityChanged(Worst);
	}
}

void AShipAlarm::StartAlarm(EShipIncidentSeverity Severity)
{
	bActive = true;
	CurrentSeverity = Severity;
	SpotA->SetVisibility(true);
	SpotB->SetVisibility(true);
	Glow->SetVisibility(true);
	ApplyLook(Severity);
	StartKlaxon(Severity);
	SetActorTickEnabled(true);
	OnAlarmStarted(Severity);
}

void AShipAlarm::StopAlarm()
{
	if (!bActive)
	{
		return;
	}
	bActive = false;
	SpotA->SetVisibility(false);
	SpotB->SetVisibility(false);
	Glow->SetVisibility(false);
	StopKlaxon();
	SetActorTickEnabled(false);
	OnAlarmStopped();
}

void AShipAlarm::ApplyLook(EShipIncidentSeverity Severity)
{
	FLinearColor Color = MinorColor;
	float SpeedScale = 1.f;
	switch (Severity)
	{
	case EShipIncidentSeverity::Critical: Color = CriticalColor; SpeedScale = 2.f; break;
	case EShipIncidentSeverity::Major: Color = MajorColor; SpeedScale = 1.5f; break;
	default: break;
	}

	for (USpotLightComponent* Spot : { SpotA.Get(), SpotB.Get() })
	{
		Spot->SetLightColor(Color);
		Spot->SetIntensity(SpotIntensity);
	}
	Glow->SetLightColor(Color);
	Glow->SetIntensity(GlowIntensity);
	CurrentRotationSpeed = RotationSpeed * SpeedScale;
}

void AShipAlarm::StartKlaxon(EShipIncidentSeverity Severity)
{
	USoundBase* Sound = MinorKlaxon;
	if (Severity == EShipIncidentSeverity::Critical && CriticalKlaxon)
	{
		Sound = CriticalKlaxon;
	}
	else if (Severity >= EShipIncidentSeverity::Major && MajorKlaxon)
	{
		Sound = MajorKlaxon;
	}
	if (!Sound)
	{
		Sound = CriticalKlaxon ? CriticalKlaxon : MajorKlaxon; // whatever is set
	}
	if (!Sound)
	{
		return;
	}

	Klaxon->SetSound(Sound);
	Klaxon->Play();

	GetWorldTimerManager().ClearTimer(KlaxonTimer);
	if (KlaxonDuration > 0.f)
	{
		GetWorldTimerManager().SetTimer(KlaxonTimer, this, &AShipAlarm::StopKlaxon, KlaxonDuration, false);
	}
}

void AShipAlarm::StopKlaxon()
{
	GetWorldTimerManager().ClearTimer(KlaxonTimer);
	if (Klaxon && Klaxon->IsPlaying())
	{
		Klaxon->FadeOut(0.5f, 0.f);
	}
}

void AShipAlarm::SilenceKlaxon()
{
	StopKlaxon();
}

void AShipAlarm::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bActive && RotatorPivot)
	{
		RotatorPivot->AddLocalRotation(FRotator(0.f, CurrentRotationSpeed * PlayerComfort::SoftenFlash(1.f, 0.5f) * DeltaSeconds, 0.f));
	}
}
