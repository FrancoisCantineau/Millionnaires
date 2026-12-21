// MetroStation.cpp
#include "MetroStation.h"
#include "MetroLineComponent.h"
#include "MetroAnnouncerComponent.h"
#include "MetroNetworkSubsystem.h"

AMetroStation::AMetroStation()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

UMetroLineComponent* AMetroStation::GetLineComponent() const
{
	if (AActor* Parent = GetAttachParentActor())
	{
		return Parent->FindComponentByClass<UMetroLineComponent>();
	}
	return nullptr;
}

void AMetroStation::BeginPlay()
{
	Super::BeginPlay();
	if (!StationId.IsNone())
	{
		if (UMetroNetworkSubsystem* Metro = UMetroNetworkSubsystem::Get(this))
		{
			Metro->RegisterStation(this);
		}
	}
}

void AMetroStation::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (!StationId.IsNone())
	{
		if (UMetroNetworkSubsystem* Metro = UMetroNetworkSubsystem::Get(this))
		{
			Metro->UnregisterStation(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

bool AMetroStation::IsOpenForTrains() const
{
	if (StationId.IsNone())
	{
		return true;
	}
	const UMetroNetworkSubsystem* Metro = UMetroNetworkSubsystem::Get(this);
	return !Metro || Metro->IsStationOpen(StationId);
}

bool AMetroStation::GetNetworkStatus(FMetroStationStatus& OutStatus) const
{
	const UMetroNetworkSubsystem* Metro = StationId.IsNone() ? nullptr : UMetroNetworkSubsystem::Get(this);
	return Metro && Metro->GetStationStatus(StationId, OutStatus);
}

void AMetroStation::HandleNetworkStateChanged(const FMetroStationStatus& Status)
{
	OnNetworkStateChanged(Status);
}

void AMetroStation::HandleAnnouncement(const FMetroAnnouncement& Announcement, bool bPowered)
{
	// Dead speakers say nothing; a board without power shows nothing either.
	if (!bPowered)
	{
		return;
	}
	TArray<UMetroAnnouncerComponent*> Announcers;
	GetComponents<UMetroAnnouncerComponent>(Announcers);
	for (UMetroAnnouncerComponent* Announcer : Announcers)
	{
		Announcer->PlayAnnouncement(Announcement);
	}
	OnAnnouncementHeard(Announcement);
}
