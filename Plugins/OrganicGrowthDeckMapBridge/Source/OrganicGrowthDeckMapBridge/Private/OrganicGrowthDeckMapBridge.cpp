#include "OrganicGrowthDeckMapBridge.h"

#include "DeckMapSubsystem.h"
#include "DeckMapTypes.h"
#include "OrganicGrowthSubsystem.h"
#include "Text/GameTextSettings.h"

#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "OrganicGrowthDeckMap"

namespace OrganicGrowthDeckMapPrivate
{
	static const FName Source(TEXT("Growth"));
	/** Level change under which the map is not redrawn. */
	static constexpr float MinLevelChange = 0.02f;
}

bool UOrganicGrowthDeckMapBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UOrganicGrowthDeckMapBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UOrganicGrowthSubsystem* GrowthSubsystem = UOrganicGrowthSubsystem::Get(&InWorld))
	{
		Growth = GrowthSubsystem;
		GrowthSubsystem->OnGrowthChanged.AddDynamic(this, &UOrganicGrowthDeckMapBridge::HandleGrowthChanged);
		GrowthSubsystem->OnHeartChanged.AddDynamic(this, &UOrganicGrowthDeckMapBridge::HandleHeartChanged);
	}
	Refresh();
}

void UOrganicGrowthDeckMapBridge::Deinitialize()
{
	if (UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get())
	{
		GrowthSubsystem->OnGrowthChanged.RemoveDynamic(this, &UOrganicGrowthDeckMapBridge::HandleGrowthChanged);
		GrowthSubsystem->OnHeartChanged.RemoveDynamic(this, &UOrganicGrowthDeckMapBridge::HandleHeartChanged);
	}
	Growth.Reset();
	Super::Deinitialize();
}

FText UOrganicGrowthDeckMapBridge::GetStageText(EGrowthStage Stage)
{
	switch (Stage)
	{
	case EGrowthStage::Spores:    return GameText::Get(TEXT("OrganicGrowthDeckMap.Stage.Spores"), LOCTEXT("Spores", "Growth: spores"));
	case EGrowthStage::Creeping:  return GameText::Get(TEXT("OrganicGrowthDeckMap.Stage.Creeping"), LOCTEXT("Creeping", "Growth: creeping"));
	case EGrowthStage::Overgrown: return GameText::Get(TEXT("OrganicGrowthDeckMap.Stage.Overgrown"), LOCTEXT("Overgrown", "Growth: overgrown"));
	case EGrowthStage::Consumed:  return GameText::Get(TEXT("OrganicGrowthDeckMap.Stage.Consumed"), LOCTEXT("Consumed", "Growth: consumed"));
	default:                      return FText::GetEmpty();
	}
}

void UOrganicGrowthDeckMapBridge::HandleGrowthChanged()
{
	const UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	if (!GrowthSubsystem)
	{
		return;
	}
	// Steps come every few seconds: redraw only when something visible moved.
	for (const FGrowthAreaState& State : GrowthSubsystem->GetAreaStates())
	{
		const float* Shown = ShownLevels.Find(State.Area);
		const float Before = Shown ? *Shown : 0.f;
		if (FMath::Abs(State.Level - Before) >= OrganicGrowthDeckMapPrivate::MinLevelChange
			|| UOrganicGrowthSubsystem::LevelToStage(Before) != State.Stage)
		{
			Refresh();
			return;
		}
	}
}

void UOrganicGrowthDeckMapBridge::HandleHeartChanged(FName HeartId, bool bAlive)
{
	Refresh();
}

void UOrganicGrowthDeckMapBridge::Refresh()
{
	const UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	UDeckMapSubsystem* Map = UDeckMapSubsystem::Get(this);
	if (!GrowthSubsystem || !Map)
	{
		return;
	}
	TSet<FGameplayTag> NowShown;
	ShownLevels.Reset();
	for (const FGrowthAreaState& State : GrowthSubsystem->GetAreaStates())
	{
		ShownLevels.Add(State.Area, State.Level);
		if (State.Stage == EGrowthStage::None)
		{
			continue;
		}
		FDeckMapZoneState ZoneState;
		ZoneState.Danger01 = FMath::Clamp(State.Level, 0.f, 1.f);
		ZoneState.Notes.Add(GetStageText(State.Stage));
		if (State.LivingHearts > 0)
		{
			ZoneState.Notes.Add(FText::Format(
				GameText::Get(TEXT("OrganicGrowthDeckMap.Hearts"), LOCTEXT("Hearts", "{0} living heart(s)")),
				FText::AsNumber(State.LivingHearts)));
		}
		Map->SetZoneState(OrganicGrowthDeckMapPrivate::Source, State.Area, ZoneState);
		NowShown.Add(State.Area);
	}
	for (const FGameplayTag& Area : ShownAreas)
	{
		if (!NowShown.Contains(Area))
		{
			Map->ClearZoneState(OrganicGrowthDeckMapPrivate::Source, Area);
		}
	}
	ShownAreas = MoveTemp(NowShown);
}

#undef LOCTEXT_NAMESPACE
