#include "DeckMapPlayerRecoveryBridge.h"

#include "BodyCarrierComponent.h"
#include "CrewMemberComponent.h"
#include "CrewRelaySubsystem.h"
#include "DeckMapSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "RecoveryPoint.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "DeckMapPlayerRecoveryBridge"

namespace DeckMapPlayerRecoveryPrivate
{
	static const FName CrewSource(TEXT("Crew"));
}

bool UDeckMapPlayerRecoveryBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UDeckMapPlayerRecoveryBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UDeckMapPlayerRecoveryBridge::Refresh), RefreshInterval, true, 0.3f);
}

void UDeckMapPlayerRecoveryBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	Super::Deinitialize();
}

void UDeckMapPlayerRecoveryBridge::Refresh()
{
	using namespace DeckMapPlayerRecoveryPrivate;

	UDeckMapSubsystem* Maps = UDeckMapSubsystem::Get(this);
	const UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(this);
	if (!Maps || !Relay)
	{
		return;
	}
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Player = PC ? PC->GetPawn() : nullptr;
	const FVector PlayerLocation = Player ? Player->GetActorLocation() : FVector::ZeroVector;

	TArray<FDeckMapMarker> Markers;
	FDeckMapRouteTarget Target;
	bool bHasTarget = false;
	double NearestDistance = TNumericLimits<double>::Max();

	for (const AActor* Body : Relay->GetDownedBodies())
	{
		const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body);
		if (!Crew || !Crew->IsDown() || Crew->IsBeingCarried())
		{
			continue;
		}
		const FText Name = Crew->DisplayName.IsEmpty() ? FText::FromName(Crew->CrewId) : Crew->DisplayName;
		FDeckMapMarker& Marker = Markers.AddDefaulted_GetRef();
		Marker.Id = Body->GetFName();
		Marker.Kind = TEXT("Crew");
		Marker.Glyph = TEXT("+");
		Marker.Label = Name;
		Marker.Detail = GameText::Get(TEXT("Crew.Map.Down"), LOCTEXT("Down", "Down, still breathing"));
		Marker.Anchor.bUseWorldLocation = true;
		Marker.Anchor.WorldLocation = Crew->GetBodyLocation();
		Marker.Priority = 58;
		Marker.bPulse = true;

		const double Distance = FVector::DistSquared(PlayerLocation, Marker.Anchor.WorldLocation);
		if (Distance < NearestDistance)
		{
			NearestDistance = Distance;
			Target.Anchor = Marker.Anchor;
			Target.Label = FText::Format(GameText::Get(TEXT("Crew.Map.GoToBody"), LOCTEXT("GoToBody", "Find {0}")), Name);
			Target.Priority = BodyRoutePriority;
			bHasTarget = true;
		}
	}

	const UBodyCarrierComponent* Carrier = Player ? Player->FindComponentByClass<UBodyCarrierComponent>() : nullptr;
	const ARecoveryPoint* Bed = Carrier && Carrier->IsCarrying() ? ARecoveryPoint::FindBodyDropPoint(this, PlayerLocation, UE_BIG_NUMBER) : nullptr;
	if (Bed)
	{
		Target.Anchor.bUseWorldLocation = true;
		Target.Anchor.WorldLocation = Bed->GetActorLocation();
		Target.Label = Bed->DisplayName.IsEmpty() ? GameText::Get(TEXT("Crew.Map.GoToBed"), LOCTEXT("GoToBed", "Infirmary")) : Bed->DisplayName;
		Target.Priority = BedRoutePriority;
		bHasTarget = true;
	}

	Maps->SetMarkers(CrewSource, Markers);
	if (bHasTarget)
	{
		Maps->SetRouteTarget(CrewSource, Target);
	}
	else
	{
		Maps->ClearRouteTarget(CrewSource);
	}
}

#undef LOCTEXT_NAMESPACE
