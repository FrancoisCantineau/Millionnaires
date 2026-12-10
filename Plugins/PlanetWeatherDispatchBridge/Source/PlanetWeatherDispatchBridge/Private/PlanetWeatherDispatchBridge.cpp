#include "PlanetWeatherDispatchBridge.h"

#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "PlanetWeatherEventDefinition.h"
#include "PlanetWeatherTags.h"
#include "Text/GameTextSettings.h"

#include "Engine/GameInstance.h"

#define LOCTEXT_NAMESPACE "PlanetWeatherDispatchBridge"

namespace
{
	bool IsOut(EDispatchMissionState State)
	{
		return State == EDispatchMissionState::Accepted || State == EDispatchMissionState::Traveling
			|| State == EDispatchMissionState::Working || State == EDispatchMissionState::Returning;
	}
}

void UPlanetWeatherDispatchBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPlanetWeatherSubsystem* Subsystem = Collection.InitializeDependency<UPlanetWeatherSubsystem>();
	UDispatchSubsystem* Dispatch = Collection.InitializeDependency<UDispatchSubsystem>();
	Super::Initialize(Collection);

	if (Subsystem)
	{
		Weather = Subsystem;
		Subsystem->OnEventChanged.AddDynamic(this, &UPlanetWeatherDispatchBridge::HandleEventChanged);
	}
	if (Dispatch)
	{
		BoundDispatch = Dispatch;
		Dispatch->OnOfferAccepted.AddDynamic(this, &UPlanetWeatherDispatchBridge::HandleOfferAccepted);
	}
}

void UPlanetWeatherDispatchBridge::Deinitialize()
{
	if (UPlanetWeatherSubsystem* Subsystem = Weather.Get())
	{
		Subsystem->OnEventChanged.RemoveDynamic(this, &UPlanetWeatherDispatchBridge::HandleEventChanged);
	}
	if (UDispatchSubsystem* Dispatch = BoundDispatch.Get())
	{
		Dispatch->OnOfferAccepted.RemoveDynamic(this, &UPlanetWeatherDispatchBridge::HandleOfferAccepted);
	}
	Weather.Reset();
	BoundDispatch.Reset();
	Hits.Reset();
	Super::Deinitialize();
}

float UPlanetWeatherDispatchBridge::GetRadioAmount(const FPlanetWeatherActiveEvent& Event)
{
	const UPlanetWeatherEventDefinition* Definition = Event.Definition;
	if (!Definition)
	{
		return 0.f;
	}
	return FMath::Max3(Definition->GetEffectAmount(PlanetWeatherTags::Effect_Interference),
		Definition->GetEffectAmount(PlanetWeatherTags::Effect_Agitation),
		Definition->GetEffectAmount(PlanetWeatherTags::Effect_Debris));
}

void UPlanetWeatherDispatchBridge::HandleEventChanged(const FPlanetWeatherActiveEvent& Event, EPlanetWeatherPhase NewPhase)
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	const UPlanetWeatherSubsystem* Subsystem = Weather.Get();
	if (!Dispatch || !Subsystem || !Event.Definition)
	{
		return;
	}

	if (NewPhase == EPlanetWeatherPhase::Forecast || NewPhase == EPlanetWeatherPhase::RampIn)
	{
		if (bLogForecasts)
		{
			for (const FPlanetWeatherForecast& Forecast : Subsystem->GetForecasts())
			{
				if (Forecast.Id == Event.Id)
				{
					Dispatch->AddLog(FGuid(), NAME_None, Forecast.StatusText, DispatchTags::Log_System);
					break;
				}
			}
		}
	}

	if (NewPhase == EPlanetWeatherPhase::Over)
	{
		for (TPair<FGuid, TSet<FGuid>>& Pair : Hits)
		{
			Pair.Value.Remove(Event.Id);
		}
		return;
	}
	if (NewPhase != EPlanetWeatherPhase::RampIn)
	{
		return;
	}
	const float Amount = GetRadioAmount(Event);
	if (Amount <= 0.f)
	{
		return;
	}
	for (const FDispatchActiveMission& Mission : Dispatch->GetActiveMissions())
	{
		if (IsOut(Mission.state))
		{
			HitMission(*Dispatch, Mission, Event, Amount);
		}
	}
}

void UPlanetWeatherDispatchBridge::HandleOfferAccepted(const FGuid& OfferId, const FGuid& MissionId)
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	const UPlanetWeatherSubsystem* Subsystem = Weather.Get();
	FDispatchActiveMission Mission;
	if (!Dispatch || !Subsystem || !Dispatch->TryGetActiveMission(MissionId, Mission))
	{
		return;
	}
	for (const FPlanetWeatherActiveEvent& Event : Subsystem->GetEvents())
	{
		const bool bRunning = Event.Phase != EPlanetWeatherPhase::Forecast && Event.Phase != EPlanetWeatherPhase::Over;
		const float Amount = GetRadioAmount(Event);
		if (bRunning && Amount > 0.f)
		{
			HitMission(*Dispatch, Mission, Event, Amount);
		}
	}
}

void UPlanetWeatherDispatchBridge::HitMission(UDispatchSubsystem& Dispatch, const FDispatchActiveMission& Mission, const FPlanetWeatherActiveEvent& Event, float Amount)
{
	TSet<FGuid>& Done = Hits.FindOrAdd(Mission.missionId);
	if (Done.Contains(Event.Id))
	{
		return;
	}
	Done.Add(Event.Id);

	Dispatch.AddMissionSuccessModifier(Mission.missionId, -MaxSuccessPenalty * Amount);
	for (const FName& AgentId : Mission.activeAgentIds)
	{
		Dispatch.AddAgentStress(AgentId, MaxStress * Amount);
	}

	const FName Speaker = Mission.activeAgentIds.Num() > 0 ? Mission.activeAgentIds[FMath::RandHelper(Mission.activeAgentIds.Num())] : NAME_None;
	TArray<FText> Lines = GameText::GetAll(TEXT("PlanetWeather.Dispatch.Static."));
	if (Lines.Num() == 0)
	{
		Lines.Add(LOCTEXT("Static.Default", "...{Agent}... static on the channel... {Event}... say again?"));
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Agent"), Speaker.IsNone() ? FText::GetEmpty() : Dispatch.GetAgentDisplayName(Speaker));
	Args.Add(TEXT("Event"), Event.Definition ? Event.Definition->DisplayName : FText::GetEmpty());
	Dispatch.AddLog(Mission.missionId, Speaker, FText::Format(Lines[FMath::RandHelper(Lines.Num())], Args), DispatchTags::Log_Radio);
}

#undef LOCTEXT_NAMESPACE
