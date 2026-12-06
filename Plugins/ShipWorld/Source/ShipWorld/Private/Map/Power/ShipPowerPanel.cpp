#include "Map/Power/ShipPowerPanel.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Map/Events/IncidentManager.h"
#include "ShipWorldTags.h"
#include "TimerManager.h"

AShipPowerPanel::AShipPowerPanel()
{
	PrimaryActorTick.bCanEverTick = false;

	PanelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PanelMesh"));
	RootComponent = PanelMesh;

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(RootComponent);
	StatusLight->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
	StatusLight->SetIntensity(20.f);
	StatusLight->SetAttenuationRadius(250.f);
	StatusLight->SetCastShadows(false);
	StatusLight->SetLightColor(PoweredColor);

	RepairPrompt = NSLOCTEXT("ShipPowerPanel", "Repair", "RÃ©tablir le courant");
	PoweredPrompt = NSLOCTEXT("ShipPowerPanel", "Powered", "Alimentation rÃ©tablie");
}

void AShipPowerPanel::BeginPlay()
{
	Super::BeginPlay();

	if (UIncidentManager* IM = GetIncidentManager())
	{
		IM->OnIncidentTriggered.AddDynamic(this, &AShipPowerPanel::HandleIncidentChanged);
		IM->OnIncidentResolved.AddDynamic(this, &AShipPowerPanel::HandleIncidentChanged);
	}

	if (bCutPowerOnBeginPlay)
	{
		GetWorldTimerManager().SetTimer(CutTimer, this, &AShipPowerPanel::CutPower, FMath::Max(CutDelay, 0.01f), false);
	}
	RefreshStatus();
}

void AShipPowerPanel::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(CutTimer);
	if (UIncidentManager* IM = GetIncidentManager())
	{
		IM->OnIncidentTriggered.RemoveDynamic(this, &AShipPowerPanel::HandleIncidentChanged);
		IM->OnIncidentResolved.RemoveDynamic(this, &AShipPowerPanel::HandleIncidentChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void AShipPowerPanel::CutPower()
{
	UIncidentManager* IM = GetIncidentManager();
	if (!IM)
	{
		return;
	}

	for (const FGameplayTag& Zone : Zones)
	{
		bool bAlreadyCut = false;
		for (const FShipIncident& Existing : IM->GetActiveIncidentsInZone(Zone))
		{
			if (Existing.IncidentTag == ShipWorldTags::Incident_Power)
			{
				bAlreadyCut = true;
				break;
			}
		}
		if (bAlreadyCut)
		{
			continue;
		}

		FShipIncident Incident;
		Incident.IncidentTag = ShipWorldTags::Incident_Power;
		Incident.AffectedZone = Zone;
		Incident.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Power);
		Incident.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Light);
		Incident.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Transit);
		Incident.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Door);
		IM->TriggerIncident(Incident);
	}
	RefreshStatus();
}

bool AShipPowerPanel::Repair()
{
	UIncidentManager* IM = GetIncidentManager();
	if (!IM)
	{
		return false;
	}

	TArray<FGuid> ToResolve;
	for (const FGameplayTag& Zone : Zones)
	{
		for (const FShipIncident& Existing : IM->GetActiveIncidentsInZone(Zone))
		{
			if (Existing.IncidentTag == ShipWorldTags::Incident_Power
				|| Existing.AffectedSystems.HasTagExact(ShipWorldTags::Incident_AffectsSystem_Power))
			{
				ToResolve.AddUnique(Existing.IncidentID);
			}
		}
	}
	for (const FGuid& ID : ToResolve)
	{
		IM->ResolveIncident(ID);
	}
	RefreshStatus();
	return ToResolve.Num() > 0;
}

bool AShipPowerPanel::IsPowerCut() const
{
	const UIncidentManager* IM = GetIncidentManager();
	if (!IM)
	{
		return false;
	}
	for (const FGameplayTag& Zone : Zones)
	{
		if (IM->IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Power, Zone))
		{
			return true;
		}
	}
	return false;
}

void AShipPowerPanel::Interact_Implementation(AActor* Interactor)
{
	if (Repair())
	{
		OnRepaired(Interactor);
	}
}

FText AShipPowerPanel::GetInteractionDisplayName_Implementation() const
{
	return IsPowerCut() ? RepairPrompt : PoweredPrompt;
}

void AShipPowerPanel::RefreshStatus()
{
	if (StatusLight)
	{
		StatusLight->SetLightColor(IsPowerCut() ? CutColor : PoweredColor);
	}
}

void AShipPowerPanel::HandleIncidentChanged(FShipIncident Incident)
{
	RefreshStatus();
}

UIncidentManager* AShipPowerPanel::GetIncidentManager() const
{
	const UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UIncidentManager>() : nullptr;
}
