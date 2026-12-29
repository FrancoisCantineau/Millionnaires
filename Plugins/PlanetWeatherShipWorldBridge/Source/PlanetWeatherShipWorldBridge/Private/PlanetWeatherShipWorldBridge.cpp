#include "PlanetWeatherShipWorldBridge.h"

#include "PlanetWeatherEventDefinition.h"
#include "PlanetWeatherLog.h"
#include "ShipWorldSettings.h"
#include "Map/Events/IncidentDefinition.h"
#include "Map/Events/IncidentManager.h"
#include "Map/Light/LightBase.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

bool UPlanetWeatherShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPlanetWeatherShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	SaveEntry.Start(*this, TEXT("WeatherIncidents"));
	if (UPlanetWeatherSubsystem* Subsystem = UPlanetWeatherSubsystem::Get(&InWorld))
	{
		Weather = Subsystem;
		Subsystem->OnEventChanged.AddDynamic(this, &UPlanetWeatherShipWorldBridge::HandleEventChanged);
		Subsystem->OnGlitch.AddDynamic(this, &UPlanetWeatherShipWorldBridge::HandleGlitch);
	}
}

void UPlanetWeatherShipWorldBridge::Deinitialize()
{
	SaveEntry.Stop();
	if (UPlanetWeatherSubsystem* Subsystem = Weather.Get())
	{
		Subsystem->OnEventChanged.RemoveDynamic(this, &UPlanetWeatherShipWorldBridge::HandleEventChanged);
		Subsystem->OnGlitch.RemoveDynamic(this, &UPlanetWeatherShipWorldBridge::HandleGlitch);
	}
	Weather.Reset();
	IncidentsToResolve.Reset();
	Super::Deinitialize();
}

FInstancedStruct UPlanetWeatherShipWorldBridge::CaptureState_Implementation() const
{
	FWeatherIncidentsSaveData Data;
	for (const TPair<FGuid, TArray<FGuid>>& Pair : IncidentsToResolve)
	{
		for (const FGuid& Incident : Pair.Value)
		{
			Data.Incidents.Add(Incident, Pair.Key);
		}
	}
	return FInstancedStruct::Make(Data);
}

void UPlanetWeatherShipWorldBridge::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FWeatherIncidentsSaveData* Data = InState.GetPtr<FWeatherIncidentsSaveData>())
	{
		IncidentsToResolve.Reset();
		for (const TPair<FGuid, FGuid>& Pair : Data->Incidents)
		{
			IncidentsToResolve.FindOrAdd(Pair.Value).Add(Pair.Key);
		}
	}
}

void UPlanetWeatherShipWorldBridge::HandleEventChanged(const FPlanetWeatherActiveEvent& Event, EPlanetWeatherPhase NewPhase)
{
	if (NewPhase == EPlanetWeatherPhase::RampIn || NewPhase == EPlanetWeatherPhase::Peak)
	{
		StartIncidents(Event, NewPhase == EPlanetWeatherPhase::Peak);
		return;
	}
	if (NewPhase != EPlanetWeatherPhase::Over)
	{
		return;
	}
	TArray<FGuid> Incidents;
	if (IncidentsToResolve.RemoveAndCopyValue(Event.Id, Incidents))
	{
		UWorld* World = GetWorld();
		UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		if (UIncidentManager* Manager = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr)
		{
			for (const FGuid& Id : Incidents)
			{
				Manager->ResolveIncident(Id);
			}
		}
	}
}

void UPlanetWeatherShipWorldBridge::StartIncidents(const FPlanetWeatherActiveEvent& Event, bool bPeak)
{
	const UPlanetWeatherEventDefinition* Definition = Event.Definition;
	UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UIncidentManager* Manager = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr;
	if (!Definition || !Manager)
	{
		return;
	}

	// Same seed for the same event: a reload does not roll again with a new result.
	FRandomStream Rng(Event.Seed + (bPeak ? 7919 : 0));
	for (const FPlanetWeatherIncidentRule& Rule : GetDefault<UPlanetWeatherShipWorldSettings>()->IncidentRules)
	{
		if (Rule.bAtPeak != bPeak || !Rule.WeatherKind.IsValid() || !Definition->Kind.MatchesTag(Rule.WeatherKind)
			|| Rng.FRand() > Rule.Chance)
		{
			continue;
		}
		UIncidentDefinition* Incident = Rule.Incident.LoadSynchronous();
		if (!Incident)
		{
			continue;
		}
		TArray<FGameplayTag> Candidates;
		Rule.Zones.GetGameplayTagArray(Candidates);
		if (Candidates.Num() == 0)
		{
			for (const FShipZoneInfo& Zone : GetDefault<UShipWorldSettings>()->Zones)
			{
				if (Zone.Zone.IsValid())
				{
					Candidates.Add(Zone.Zone);
				}
			}
		}
		if (Candidates.Num() == 0)
		{
			// Never a whole-ship incident by accident: list zones on the rule or in Ship World settings.
			UE_LOG(LogPlanetWeather, Warning, TEXT("Planet Weather - Ship: rule for %s has no zone (and Ship World > Zones is empty): skipped."), *Rule.WeatherKind.ToString());
			continue;
		}
		const FGameplayTag Zone = Candidates[Rng.RandHelper(Candidates.Num())];
		const FGuid IncidentId = Manager->TriggerIncidentFromDefinition(Incident, Zone);
		if (IncidentId.IsValid() && Rule.bResolveWhenWeatherEnds)
		{
			IncidentsToResolve.FindOrAdd(Event.Id).Add(IncidentId);
		}
	}
}

void UPlanetWeatherShipWorldBridge::HandleGlitch(float Duration, float Strength)
{
	const UPlanetWeatherShipWorldSettings* Settings = GetDefault<UPlanetWeatherShipWorldSettings>();
	UWorld* World = GetWorld();
	const APawn* Player = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (!Settings->bLampsReactToGlitches || !Player)
	{
		return;
	}
	const FVector Center = Player->GetActorLocation();
	const float RadiusSq = FMath::Square(Settings->LampRadius);
	const float Chance = FMath::Clamp(Settings->LampChance * Strength, 0.f, 1.f);
	for (TActorIterator<ALightBase> It(World); It; ++It)
	{
		ALightBase* Lamp = *It;
		if (!Lamp || !Lamp->IsLit() || FVector::DistSquared(Lamp->GetActorLocation(), Center) > RadiusSq || FMath::FRand() > Chance)
		{
			continue;
		}
		if (Strength > 0.7f && FMath::FRand() < Settings->BlinkOutShare)
		{
			Lamp->BlinkOut(Duration * FMath::FRandRange(0.8f, 1.6f));
		}
		else
		{
			Lamp->Sputter(Duration * FMath::FRandRange(0.6f, 1.2f));
		}
	}
}
