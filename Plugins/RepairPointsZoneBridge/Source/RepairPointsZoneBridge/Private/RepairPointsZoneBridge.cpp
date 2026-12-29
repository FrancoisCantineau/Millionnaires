#include "RepairPointsZoneBridge.h"

#include "Engine/World.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.h"
#include "RepairPointsSubsystem.h"
#include "RepairRecipe.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"
#include "ZoneDefinition.h"
#include "ZoneResourceSubsystem.h"

#define LOCTEXT_NAMESPACE "RepairPointsZone"

namespace RepairPointsZonePrivate
{
	static const FName NoteSource(TEXT("PartsWhere"));
}

bool URepairPointsZoneBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void URepairPointsZoneBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &URepairPointsZoneBridge::Refresh), RefreshSeconds, true, 0.5f);
}

void URepairPointsZoneBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	Super::Deinitialize();
}

void URepairPointsZoneBridge::Refresh()
{
	UWorld* World = GetWorld();
	UMissionRunSubsystem* Missions = World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	const URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(World);
	if (!Missions || !Points || !Points->ArePartsCounted())
	{
		return;
	}
	TArray<UMissionDefinition*> OnBoard = Missions->GetOfferedMissions();
	if (Missions->IsMissionRunning())
	{
		OnBoard.Add(Missions->GetActiveMission());
	}
	for (const TWeakObjectPtr<UMissionDefinition>& Old : Noted)
	{
		if (Old.IsValid() && !OnBoard.Contains(Old.Get()))
		{
			Missions->SetMissionNote(Old.Get(), RepairPointsZonePrivate::NoteSource, FText::GetEmpty(), {});
		}
	}
	Noted.Reset();

	for (UMissionDefinition* Mission : OnBoard)
	{
		TArray<FText> Lines;
		TSet<FGameplayTag> Told;
		const bool bRunning = Missions->IsMissionRunning() && Missions->GetActiveMission() == Mission;
		for (const FGameplayTag& Objective : Mission->GetRequiredObjectives())
		{
			const URepairRecipe* Recipe = bRunning && Missions->IsObjectiveCompleted(Objective) ? nullptr : Points->FindRecipe(Objective);
			if (!Recipe)
			{
				continue;
			}
			for (const FRepairPart& Part : Recipe->Parts)
			{
				bool bAlready = false;
				Told.Add(Part.Resource, &bAlready);
				if (Part.Resource.IsValid() && !bAlready)
				{
					Lines.Add(DescribeSources(Part));
				}
			}
		}
		Missions->SetMissionNote(Mission, RepairPointsZonePrivate::NoteSource, FText::GetEmpty(), Lines);
		Noted.Add(Mission);
	}
}

FText URepairPointsZoneBridge::DescribeSources(const FRepairPart& Part) const
{
	const UZoneResourceSubsystem* Zones = UZoneResourceSubsystem::Get(GetWorld());
	TArray<FText> Names;
	int32 Found = 0;
	if (Zones)
	{
		FZoneResourceQuery Query;
		Query.Resource = Part.Resource;
		Query.MinAmount = 0.f; // the empty ones too
		Query.Sort = EZoneResourceSort::Nearest;
		Query.bOnlyKnownZones = true;
		for (const FZoneResourceQueryResult& Zone : Zones->FindZonesWithResource(Query))
		{
			if (Found >= MaxZones)
			{
				break;
			}
			const FText ZoneName = Zone.Definition ? Zone.Definition->GetDisplayNameOrTag() : FText::FromName(Zone.Zone.GetTagName());
			if (Zone.Available < 1.f)
			{
				Names.Add(FText::Format(GameText::Get(TEXT("RepairPointsZone.Empty"), LOCTEXT("Empty", "{0} (empty)")), ZoneName));
				continue;
			}
			Names.Add(ZoneName);
			++Found;
		}
	}
	if (Found == 0)
	{
		Names.Add(GameText::Get(TEXT("RepairPointsZone.Nowhere"), LOCTEXT("Nowhere", "no known zone has any left")));
	}
	return FText::Format(GameText::Get(TEXT("RepairPointsZone.Where"), LOCTEXT("Where", "{0}: {1}")), Part.Name, FText::Join(LOCTEXT("Separator", ", "), Names));
}

#undef LOCTEXT_NAMESPACE
