#include "DeckMapShipMissionBridge.h"

#include "DeckMapSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "MissionAreaVolume.h"
#include "MissionDefinition.h"
#include "MissionObjectiveComponent.h"
#include "MissionRunSubsystem.h"
#include "TimerManager.h"
#include "UObject/UObjectIterator.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "DeckMapShipMissionBridge"

namespace
{
	const FName SourceName(TEXT("Mission"));
}

bool UDeckMapShipMissionBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UDeckMapShipMissionBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UDeckMapShipMissionBridge::Refresh), RefreshInterval, true, 0.2f);
}

void UDeckMapShipMissionBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	Super::Deinitialize();
}

void UDeckMapShipMissionBridge::Refresh()
{
	UWorld* World = GetWorld();
	UDeckMapSubsystem* Maps = World ? World->GetSubsystem<UDeckMapSubsystem>() : nullptr;
	const UMissionRunSubsystem* Missions = World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	if (!Maps)
	{
		return;
	}

	const UMissionDefinition* Mission = Missions ? Missions->GetActiveMission() : nullptr;
	if (!Missions || !Mission || !Missions->IsMissionRunning())
	{
		Maps->ClearMarkers(SourceName);
		Maps->ClearRouteTarget(SourceName);
		return;
	}

	const APlayerController* PC = World->GetFirstPlayerController();
	const APawn* Player = PC ? PC->GetPawn() : nullptr;
	const FVector PlayerLocation = Player ? Player->GetActorLocation() : FVector::ZeroVector;

	TArray<FDeckMapMarker> Markers;
	const AActor* Nearest = nullptr;
	FGameplayTag NearestTag;
	double NearestDist = TNumericLimits<double>::Max();

	for (TObjectIterator<UMissionObjectiveComponent> It; It; ++It)
	{
		const UMissionObjectiveComponent* Objective = *It;
		const AActor* Owner = Objective ? Objective->GetOwner() : nullptr;
		if (!Owner || Owner->GetWorld() != World || !Objective->IsPending())
		{
			continue;
		}
		FDeckMapMarker& Marker = Markers.AddDefaulted_GetRef();
		Marker.Id = Owner->GetFName();
		Marker.Kind = TEXT("Objective");
		Marker.Glyph = TEXT("!");
		Marker.Label = Mission->GetObjectiveText(Objective->ObjectiveTag);
		Marker.Detail = Mission->Title;
		Marker.Anchor.bUseWorldLocation = true;
		Marker.Anchor.WorldLocation = Owner->GetActorLocation();
		Marker.Priority = 60;
		Marker.bPulse = true;

		const double Dist = FVector::DistSquared(PlayerLocation, Owner->GetActorLocation());
		if (Dist < NearestDist)
		{
			NearestDist = Dist;
			Nearest = Owner;
			NearestTag = Objective->ObjectiveTag;
		}
	}

	FDeckMapRouteTarget Target;
	Target.Priority = RoutePriority;
	bool bHasTarget = false;

	FMissionReturnHold Hold;
	if (Missions->GetReturnHold(Hold) && Hold.Location.IsSet())
	{
		Target.Anchor.bUseWorldLocation = true;
		Target.Anchor.WorldLocation = Hold.Location.GetValue();
		Target.Label = FText::Format(GameText::Get(TEXT("DeckMapMission.GoObjective"), LOCTEXT("GoObjective", "{0}: {1}")), Mission->Title, Hold.Text);
		bHasTarget = true;
	}
	else if (Nearest)
	{
		Target.Anchor.bUseWorldLocation = true;
		Target.Anchor.WorldLocation = Nearest->GetActorLocation();
		Target.Label = FText::Format(GameText::Get(TEXT("DeckMapMission.GoObjective"), LOCTEXT("GoObjective", "{0}: {1}")), Mission->Title, Mission->GetObjectiveText(NearestTag));
		bHasTarget = true;
	}
	else if (Missions->GetState() == EMissionRunState::Returning && Mission->ReturnAreaTag.IsValid())
	{
		for (TActorIterator<AMissionAreaVolume> It(World); It; ++It)
		{
			if (It->AreaTag == Mission->ReturnAreaTag)
			{
				Target.Anchor.bUseWorldLocation = true;
				Target.Anchor.WorldLocation = It->GetActorLocation();
				Target.Label = FText::Format(GameText::Get(TEXT("DeckMapMission.GoBack"), LOCTEXT("GoBack", "{0}: way back")), Mission->Title);
				bHasTarget = true;

				FDeckMapMarker& Marker = Markers.AddDefaulted_GetRef();
				Marker.Id = It->GetFName();
				Marker.Kind = TEXT("Return");
				Marker.Glyph = TEXT("R");
				Marker.Label = GameText::Get(TEXT("DeckMapMission.ReturnArea"), LOCTEXT("ReturnArea", "Way back"));
				Marker.Detail = Mission->Title;
				Marker.Anchor = Target.Anchor;
				Marker.Priority = 55;
				Marker.bPulse = true;
				break;
			}
		}
	}

	Maps->SetMarkers(SourceName, Markers);
	if (bHasTarget)
	{
		Maps->SetRouteTarget(SourceName, Target);
	}
	else
	{
		Maps->ClearRouteTarget(SourceName);
	}
}

#undef LOCTEXT_NAMESPACE
