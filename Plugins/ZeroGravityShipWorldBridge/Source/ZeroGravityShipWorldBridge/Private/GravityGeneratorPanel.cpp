#include "GravityGeneratorPanel.h"

#include "ZeroGravityShipWorldTags.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "GravityGeneratorPanel"

AGravityGeneratorPanel::AGravityGeneratorPanel()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	PanelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PanelMesh"));
	RootComponent = PanelMesh;

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(RootComponent);
	StatusLight->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
	StatusLight->SetIntensity(BaseLightIntensity);
	StatusLight->SetAttenuationRadius(300.f);
	StatusLight->SetCastShadows(false);
	StatusLight->SetLightColor(RunningColor);
}

void AGravityGeneratorPanel::BeginPlay()
{
	Super::BeginPlay();
	if (UIncidentManager* IM = GetIncidentManager())
	{
		IM->OnIncidentTriggered.AddDynamic(this, &AGravityGeneratorPanel::HandleIncidentChanged);
		IM->OnIncidentResolved.AddDynamic(this, &AGravityGeneratorPanel::HandleIncidentChanged);
	}
	RefreshStatus();
}

void AGravityGeneratorPanel::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UIncidentManager* IM = GetIncidentManager())
	{
		IM->OnIncidentTriggered.RemoveDynamic(this, &AGravityGeneratorPanel::HandleIncidentChanged);
		IM->OnIncidentResolved.RemoveDynamic(this, &AGravityGeneratorPanel::HandleIncidentChanged);
	}
	Super::EndPlay(EndPlayReason);
}

bool AGravityGeneratorPanel::Repair()
{
	UIncidentManager* IM = GetIncidentManager();
	if (!IM)
	{
		return false;
	}
	int32 Resolved = 0;
	for (const FGameplayTag& Zone : Zones)
	{
		Resolved += IM->ResolveIncidentsMatching(ZeroGravityShipWorldTags::Incident_Gravity, Zone, true);
	}
	// A ship-wide failure (no zone) is repaired from any generator.
	TArray<FGuid> ShipWide;
	for (const FShipIncident& Incident : IM->GetActiveIncidents())
	{
		if (!Incident.AffectedZone.IsValid() && Incident.IncidentTag.MatchesTag(ZeroGravityShipWorldTags::Incident_Gravity))
		{
			ShipWide.Add(Incident.IncidentID);
		}
	}
	for (const FGuid& Id : ShipWide)
	{
		IM->ResolveIncident(Id);
		++Resolved;
	}
	RefreshStatus();
	return Resolved > 0;
}

bool AGravityGeneratorPanel::IsFailing() const
{
	const UIncidentManager* IM = GetIncidentManager();
	if (!IM)
	{
		return false;
	}
	// Only what this panel can repair: generator failures (a power cut that took the gravity with
	// it is repaired at the power panel).
	for (const FShipIncident& Incident : IM->GetActiveIncidents())
	{
		if (!Incident.IncidentTag.MatchesTag(ZeroGravityShipWorldTags::Incident_Gravity))
		{
			continue;
		}
		for (const FGameplayTag& Zone : Zones)
		{
			// Same reach as Repair: the panel's zones and their sub-zones, or a ship-wide failure.
			if (UIncidentManager::DoesIncidentAffect(Incident, ZeroGravityShipWorldTags::Incident_AffectsSystem_Gravity, Zone)
				|| (Incident.AffectedZone.IsValid() && Incident.AffectedZone.MatchesTag(Zone)))
			{
				return true;
			}
		}
	}
	return false;
}

void AGravityGeneratorPanel::Interact_Implementation(AActor* Interactor)
{
	if (Repair())
	{
		OnRepaired(Interactor);
	}
}

FText AGravityGeneratorPanel::GetInteractionDisplayName_Implementation() const
{
	return IsFailing()
		? GameText::Get(TEXT("ZeroGravity.Panel.Repair"), LOCTEXT("Repair", "Restart the gravity generator"))
		: GameText::Get(TEXT("ZeroGravity.Panel.Running"), LOCTEXT("Running", "Gravity generator running"));
}

void AGravityGeneratorPanel::RefreshStatus()
{
	const bool bFailing = IsFailing();
	if (StatusLight)
	{
		StatusLight->SetLightColor(bFailing ? FailingColor : RunningColor);
		StatusLight->SetIntensity(BaseLightIntensity);
	}
	SetActorTickEnabled(bFailing);
}

void AGravityGeneratorPanel::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// Slow blink while failing: readable from across a dark room.
	if (StatusLight && GetWorld())
	{
		const float Blink = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 4.0f);
		StatusLight->SetIntensity(BaseLightIntensity * (0.15f + 0.85f * Blink));
	}
}

void AGravityGeneratorPanel::HandleIncidentChanged(FShipIncident Incident)
{
	RefreshStatus();
}

UIncidentManager* AGravityGeneratorPanel::GetIncidentManager() const
{
	const UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UIncidentManager>() : nullptr;
}

#undef LOCTEXT_NAMESPACE
