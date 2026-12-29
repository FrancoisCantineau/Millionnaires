#include "Map/Power/ShipPowerPanel.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Map/Events/IncidentManager.h"
#include "ShipWorldTags.h"
#include "TimerManager.h"
#include "Text/GameTextSettings.h"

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

	RepairPrompt = GameText::Get(TEXT("ShipPowerPanel.Repair"), NSLOCTEXT("ShipPowerPanel", "Repair", "Restore the power"));
	BlockedPrompt = GameText::Get(TEXT("ShipPowerPanel.Blocked"), NSLOCTEXT("ShipPowerPanel", "Blocked", "The breakers trip again: deal with the zone first"));
	PoweredPrompt = GameText::Get(TEXT("ShipPowerPanel.Powered"), NSLOCTEXT("ShipPowerPanel", "Powered", "Power restored"));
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
		GetWorldTimerManager().SetTimer(CutTimer, this, &AShipPowerPanel::CutPowerAtStart, FMath::Max(CutDelay, 0.01f), false);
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

void AShipPowerPanel::CutPowerAtStart()
{
	UIncidentManager* IM = GetIncidentManager();
	// Once per game: a cut already repaired must not come back with a loaded save.
	if (IM && IM->ClaimStartingProblem(FName(*UWorld::RemovePIEPrefix(GetPathName()))))
	{
		CutPower();
	}
}

void AShipPowerPanel::CutPower()
{
	if (UIncidentManager* IM = GetIncidentManager())
	{
		for (const FGameplayTag& Zone : Zones)
		{
			IM->CutPower(Zone); // does nothing in a zone already cut
		}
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

	// The panel feeds its zones and their sub-zones (Zone.Quarter also feeds Zone.Quarter.Deck2).
	int32 Restored = 0;
	for (const FGameplayTag& Zone : Zones)
	{
		Restored += IM->RestorePower(Zone, -1, true);
	}
	RefreshStatus();
	return Restored > 0;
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
		if (IM->IsPowerCut(Zone))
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
	const UIncidentManager* IM = GetIncidentManager();
	bool bFault = false;
	bool bBlocked = false;
	for (const FGameplayTag& Zone : Zones)
	{
		if (IM && IM->IsPowerCut(Zone))
		{
			(IM->CanRestorePower(Zone) ? bFault : bBlocked) = true;
		}
	}
	return bFault ? RepairPrompt : (bBlocked ? BlockedPrompt : PoweredPrompt);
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
