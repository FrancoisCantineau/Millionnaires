#include "OrganicGrowthShipWorldBridge.h"

#include "OrganicGrowthShipWorldTags.h"
#include "OrganicGrowthSubsystem.h"
#include "ShipWorldSettings.h"
#include "ShipWorldTags.h"
#include "Map/Events/IncidentDefinition.h"
#include "Time/GameClockSubsystem.h"

#include "Engine/GameInstance.h"
#include "NativeGameplayTags.h"

const FName UOrganicGrowthShipWorldBridge::ModifierSource(TEXT("ShipWorld.Incidents"));

// Incident types of the default rules that ShipWorld does not declare itself (the project lists them
// in DefaultGameplayTags.ini). Native so the settings' defaults never look tags up too early.
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_OrganicGrowthShip_Incident_Fire, "Incident.Fire");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_OrganicGrowthShip_Incident_HullBreach, "Incident.HullBreach");

// ---- Settings ---------------------------------------------------------------------------------

UOrganicGrowthShipWorldSettings::UOrganicGrowthShipWorldSettings()
{
	// Defaults for any ship; Millionnaires tunes them in DefaultGame.ini if needed.
	FGrowthIncidentRule PowerCut;
	PowerCut.IncidentTag = ShipWorldTags::Incident_Power;
	PowerCut.RateMultiplier = 1.5f; // dark, warm, no air scrubbing: it loves it
	IncidentRules.Add(PowerCut);

	FGrowthIncidentRule Fire;
	Fire.IncidentTag = TAG_OrganicGrowthShip_Incident_Fire;
	Fire.RateMultiplier = 0.f;
	Fire.ScorchOnStart = 0.15f;
	IncidentRules.Add(Fire);

	FGrowthIncidentRule Breach;
	Breach.IncidentTag = TAG_OrganicGrowthShip_Incident_HullBreach;
	Breach.RateMultiplier = 0.4f; // vacuum and cold
	IncidentRules.Add(Breach);

	FGrowthDamageRule Overgrown;
	Overgrown.Stage = EGrowthStage::Overgrown;
	Overgrown.Severity = EShipIncidentSeverity::Minor;
	Overgrown.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Light);
	DamageRules.Add(Overgrown);

	FGrowthDamageRule Consumed;
	Consumed.Stage = EGrowthStage::Consumed;
	Consumed.Severity = EShipIncidentSeverity::Major;
	Consumed.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Light);
	Consumed.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Door);
	Consumed.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Power);
	DamageRules.Add(Consumed);
}

// ---- Life -------------------------------------------------------------------------------------

void UOrganicGrowthShipWorldBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UIncidentManager* IM = Collection.InitializeDependency<UIncidentManager>();
	UOrganicGrowthSubsystem* GrowthSubsystem = Collection.InitializeDependency<UOrganicGrowthSubsystem>();
	Collection.InitializeDependency<UGameClockSubsystem>();
	Super::Initialize(Collection);

	Incidents = IM;
	Growth = GrowthSubsystem;

	if (IM)
	{
		IM->OnIncidentTriggered.AddDynamic(this, &UOrganicGrowthShipWorldBridge::HandleIncidentTriggered);
		IM->OnIncidentEscalated.AddDynamic(this, &UOrganicGrowthShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.AddDynamic(this, &UOrganicGrowthShipWorldBridge::HandleIncidentResolved);
		IM->OnIncidentsRestored.AddDynamic(this, &UOrganicGrowthShipWorldBridge::HandleIncidentsRestored);
	}
	if (GrowthSubsystem)
	{
		GrowthSubsystem->OnStageChanged.AddDynamic(this, &UOrganicGrowthShipWorldBridge::HandleStageChanged);
		GrowthSubsystem->OnStepped.AddDynamic(this, &UOrganicGrowthShipWorldBridge::HandleGrowthStepped);
		GrowthSubsystem->OnGrowthRestored.AddDynamic(this, &UOrganicGrowthShipWorldBridge::HandleGrowthRestored);
	}

	ImportZoneNeighbours();
	RefreshRateModifiers();
}

void UOrganicGrowthShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* IM = Incidents.Get())
	{
		IM->OnIncidentTriggered.RemoveDynamic(this, &UOrganicGrowthShipWorldBridge::HandleIncidentTriggered);
		IM->OnIncidentEscalated.RemoveDynamic(this, &UOrganicGrowthShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.RemoveDynamic(this, &UOrganicGrowthShipWorldBridge::HandleIncidentResolved);
		IM->OnIncidentsRestored.RemoveDynamic(this, &UOrganicGrowthShipWorldBridge::HandleIncidentsRestored);
	}
	if (UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get())
	{
		GrowthSubsystem->OnStageChanged.RemoveDynamic(this, &UOrganicGrowthShipWorldBridge::HandleStageChanged);
		GrowthSubsystem->OnStepped.RemoveDynamic(this, &UOrganicGrowthShipWorldBridge::HandleGrowthStepped);
		GrowthSubsystem->OnGrowthRestored.RemoveDynamic(this, &UOrganicGrowthShipWorldBridge::HandleGrowthRestored);
		GrowthSubsystem->ClearRateModifiersFromSource(ModifierSource);
	}
	Incidents.Reset();
	Growth.Reset();
	Super::Deinitialize();
}

double UOrganicGrowthShipWorldBridge::Now() const
{
	const UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr;
	return Clock ? Clock->GetGameTimeSeconds() : 0.0;
}

void UOrganicGrowthShipWorldBridge::ImportZoneNeighbours()
{
	UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	if (!GrowthSubsystem || !GetDefault<UOrganicGrowthShipWorldSettings>()->bImportZoneNeighbours)
	{
		return;
	}
	for (const FShipZoneInfo& Zone : GetDefault<UShipWorldSettings>()->Zones)
	{
		if (Zone.Zone.IsValid() && !Zone.Neighbours.IsEmpty())
		{
			GrowthSubsystem->AddNeighbours(Zone.Zone, Zone.Neighbours);
		}
	}
}

// ---- Incidents -> growth ----------------------------------------------------------------------

const FGrowthIncidentRule* UOrganicGrowthShipWorldBridge::FindRule(const FGameplayTag& IncidentTag) const
{
	if (!IncidentTag.IsValid() || IncidentTag.MatchesTag(OrganicGrowthShipWorldTags::Incident_Growth))
	{
		return nullptr;
	}
	// The most precise rule wins (Incident.Power.Substation before Incident.Power).
	const FGrowthIncidentRule* Best = nullptr;
	for (const FGrowthIncidentRule& Rule : GetDefault<UOrganicGrowthShipWorldSettings>()->IncidentRules)
	{
		if (Rule.IncidentTag.IsValid() && IncidentTag.MatchesTag(Rule.IncidentTag)
			&& (!Best || Rule.IncidentTag.MatchesTag(Best->IncidentTag)))
		{
			Best = &Rule;
		}
	}
	return Best;
}

TArray<FGameplayTag> UOrganicGrowthShipWorldBridge::GetAreasReachedBy(const FGameplayTag& Zone) const
{
	TArray<FGameplayTag> Result;
	const UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	if (!GrowthSubsystem)
	{
		return Result;
	}
	for (const FGrowthAreaState& State : GrowthSubsystem->GetAreaStates())
	{
		// Empty zone = the whole ship. Otherwise areas inside the zone, or the area holding it.
		if (!Zone.IsValid() || State.Area.MatchesTag(Zone) || Zone.MatchesTag(State.Area))
		{
			Result.Add(State.Area);
		}
	}
	return Result;
}

void UOrganicGrowthShipWorldBridge::RefreshRateModifiers()
{
	UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	const UIncidentManager* IM = Incidents.Get();
	if (!GrowthSubsystem)
	{
		return;
	}
	TMap<FGameplayTag, float> Multipliers;
	if (IM)
	{
		for (const FShipIncident& Incident : IM->GetActiveIncidents())
		{
			const FGrowthIncidentRule* Rule = Incident.bIsResolved ? nullptr : FindRule(Incident.IncidentTag);
			if (!Rule || FMath::IsNearlyEqual(Rule->RateMultiplier, 1.f))
			{
				continue;
			}
			for (const FGameplayTag& Area : GetAreasReachedBy(Incident.AffectedZone))
			{
				Multipliers.FindOrAdd(Area, 1.f) *= Rule->RateMultiplier;
			}
		}
	}
	GrowthSubsystem->ClearRateModifiersFromSource(ModifierSource);
	for (const TPair<FGameplayTag, float>& Pair : Multipliers)
	{
		GrowthSubsystem->SetRateModifier(Pair.Key, ModifierSource, Pair.Value);
	}
}

void UOrganicGrowthShipWorldBridge::HandleIncidentTriggered(FShipIncident Incident)
{
	if (const UIncidentManager* IM = Incidents.Get(); IM && IM->IsRestoring())
	{
		return; // a save coming back, not a new problem: HandleIncidentsRestored catches up
	}
	UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	const FGrowthIncidentRule* Rule = FindRule(Incident.IncidentTag);
	if (GrowthSubsystem && Rule && !HandledIncidents.Contains(Incident.IncidentID))
	{
		HandledIncidents.Add(Incident.IncidentID);
		for (const FGameplayTag& Area : GetAreasReachedBy(Incident.AffectedZone))
		{
			if (Rule->SeedOnStart > 0.f)
			{
				GrowthSubsystem->Seed(Area, Rule->SeedOnStart);
			}
			if (Rule->ScorchOnStart > 0.f)
			{
				GrowthSubsystem->Scorch(Area, Rule->ScorchOnStart, -1.f, nullptr);
			}
		}
	}
	RefreshRateModifiers();
}

void UOrganicGrowthShipWorldBridge::HandleIncidentChanged(FShipIncident Incident)
{
	RefreshRateModifiers();
}

void UOrganicGrowthShipWorldBridge::HandleIncidentResolved(FShipIncident Incident)
{
	if (const UIncidentManager* IM = Incidents.Get(); IM && IM->IsRestoring())
	{
		return; // nobody repaired it
	}
	HandledIncidents.Remove(Incident.IncidentID);
	RefreshRateModifiers();

	// One of ours resolved by someone else = repaired by the player (or a mission, the console).
	const UOrganicGrowthShipWorldSettings* Settings = GetDefault<UOrganicGrowthShipWorldSettings>();
	const float HoldHours = Settings->RepairHoldHours;
	FGameplayTag RepairedArea;
	for (auto It = OwnIncidents.CreateIterator(); It; ++It)
	{
		if (It.Value().IncidentID == Incident.IncidentID)
		{
			if (!bResolvingOwn)
			{
				RepairedArea = It.Key();
				const UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr;
				const double HoldSeconds = Clock ? Clock->HoursToGameSeconds(HoldHours) : HoldHours * 3600.0;
				RepairedUntil.Add(It.Key(), Now() + HoldSeconds);
			}
			It.RemoveCurrent();
			break;
		}
	}
	// After the loop: burning may change the stage, which reads the incidents again.
	UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	if (GrowthSubsystem && RepairedArea.IsValid() && Settings->RepairLevelDrop > 0.f)
	{
		GrowthSubsystem->Scorch(RepairedArea, Settings->RepairLevelDrop, HoldHours, nullptr);
	}
}

void UOrganicGrowthShipWorldBridge::HandleIncidentsRestored()
{
	HandledIncidents.Reset();
	if (const UIncidentManager* IM = Incidents.Get())
	{
		// Saved incidents already applied their start effects: do not seed or scorch twice.
		for (const FShipIncident& Incident : IM->GetActiveIncidents())
		{
			HandledIncidents.Add(Incident.IncidentID);
		}
	}
	RebuildOwnIncidents();
	RefreshRateModifiers();
	RefreshDamage();
}

// ---- Growth -> ship damage --------------------------------------------------------------------

const FGrowthDamageRule* UOrganicGrowthShipWorldBridge::FindDamageRule(EGrowthStage Stage) const
{
	const FGrowthDamageRule* Best = nullptr;
	for (const FGrowthDamageRule& Rule : GetDefault<UOrganicGrowthShipWorldSettings>()->DamageRules)
	{
		if (Rule.Stage != EGrowthStage::None && static_cast<uint8>(Rule.Stage) <= static_cast<uint8>(Stage)
			&& (!Best || static_cast<uint8>(Rule.Stage) > static_cast<uint8>(Best->Stage)))
		{
			Best = &Rule;
		}
	}
	return Best;
}

void UOrganicGrowthShipWorldBridge::RebuildOwnIncidents()
{
	OwnIncidents.Reset();
	const UIncidentManager* IM = Incidents.Get();
	const UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	if (!IM)
	{
		return;
	}
	for (const FShipIncident& Incident : IM->GetActiveIncidents())
	{
		if (Incident.IncidentTag == OrganicGrowthShipWorldTags::Incident_Growth && Incident.AffectedZone.IsValid())
		{
			FOwnIncident& Own = OwnIncidents.FindOrAdd(Incident.AffectedZone);
			Own.IncidentID = Incident.IncidentID;
			// The stage it was raised for is not saved: the zone's current stage gives the same rule.
			Own.Stage = GrowthSubsystem ? GrowthSubsystem->GetStage(Incident.AffectedZone) : EGrowthStage::None;
		}
	}
}

void UOrganicGrowthShipWorldBridge::RefreshDamage()
{
	UIncidentManager* IM = Incidents.Get();
	const UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	if (!IM || !GrowthSubsystem)
	{
		return;
	}
	const UOrganicGrowthShipWorldSettings* Settings = GetDefault<UOrganicGrowthShipWorldSettings>();
	const double CurrentTime = Now();

	// Wanted rule per area.
	TMap<FGameplayTag, const FGrowthDamageRule*> Wanted;
	for (const FGrowthAreaState& State : GrowthSubsystem->GetAreaStates())
	{
		const FGrowthDamageRule* Rule = FindDamageRule(State.Stage);
		const double* Repaired = RepairedUntil.Find(State.Area);
		if (Rule && !(Repaired && *Repaired > CurrentTime))
		{
			Wanted.Add(State.Area, Rule);
		}
	}

	// Resolve what is no longer wanted or no longer right (systems change with the stage).
	TArray<FGameplayTag> ToRemove;
	for (const TPair<FGameplayTag, FOwnIncident>& Pair : OwnIncidents)
	{
		const FGrowthDamageRule* const* Rule = Wanted.Find(Pair.Key);
		if (!Rule || FindDamageRule(Pair.Value.Stage) != *Rule)
		{
			ToRemove.Add(Pair.Key);
		}
	}
	for (const FGameplayTag& Area : ToRemove)
	{
		const FGuid IncidentID = OwnIncidents.FindChecked(Area).IncidentID;
		OwnIncidents.Remove(Area);
		TGuardValue<bool> Guard(bResolvingOwn, true);
		IM->ResolveIncident(IncidentID);
	}

	UIncidentDefinition* Definition = Settings->DamageIncidentDefinition.LoadSynchronous();
	for (const TPair<FGameplayTag, const FGrowthDamageRule*>& Pair : Wanted)
	{
		if (OwnIncidents.Contains(Pair.Key))
		{
			continue;
		}
		FShipIncident Incident;
		Incident.IncidentTag = OrganicGrowthShipWorldTags::Incident_Growth;
		Incident.AffectedZone = Pair.Key;
		Incident.AffectedFloor = -1;
		Incident.AffectedSystems = Pair.Value->AffectedSystems;
		Incident.Severity = Pair.Value->Severity;
		Incident.Definition = Definition;
		const FGuid IncidentID = IM->TriggerIncident(Incident);
		FOwnIncident& Own = OwnIncidents.Add(Pair.Key);
		Own.Stage = Pair.Value->Stage;
		Own.IncidentID = IncidentID;
	}

	// Repairs that ran out are forgotten.
	for (auto It = RepairedUntil.CreateIterator(); It; ++It)
	{
		if (It.Value() <= CurrentTime)
		{
			It.RemoveCurrent();
		}
	}
}

void UOrganicGrowthShipWorldBridge::HandleStageChanged(FGameplayTag Area, EGrowthStage NewStage, EGrowthStage OldStage)
{
	RefreshDamage();
}

void UOrganicGrowthShipWorldBridge::HandleGrowthStepped(float GameHours)
{
	// Repairs run out with time, and the first step after a start picks up the starting levels.
	RefreshDamage();
}

void UOrganicGrowthShipWorldBridge::HandleGrowthRestored()
{
	RepairedUntil.Reset(); // times of the game before the load
	ImportZoneNeighbours();
	RebuildOwnIncidents();
	RefreshRateModifiers();
	RefreshDamage();
}
