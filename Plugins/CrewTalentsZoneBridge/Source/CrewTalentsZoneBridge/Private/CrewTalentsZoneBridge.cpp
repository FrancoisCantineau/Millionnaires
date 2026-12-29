#include "CrewTalentsZoneBridge.h"

#include "CrewTalentsSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "ZoneDefinition.h"
#include "ZoneResourceSubsystem.h"

bool UCrewTalentsZoneBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCrewTalentsZoneBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UCrewTalentsZoneBridge::Refresh), 0.5f, true, 0.2f);
}

void UCrewTalentsZoneBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	if (UCrewTalentsSubsystem* Talents = UCrewTalentsSubsystem::Get(GetWorld()))
	{
		Talents->SetSurroundings(FGameplayTagContainer());
	}
	Super::Deinitialize();
}

void UCrewTalentsZoneBridge::Refresh()
{
	const UWorld* World = GetWorld();
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	const UZoneResourceSubsystem* Zones = UZoneResourceSubsystem::Get(World);
	UCrewTalentsSubsystem* Talents = UCrewTalentsSubsystem::Get(World);
	if (!Pawn || !Zones || !Talents)
	{
		return;
	}
	const FGameplayTag Zone = Zones->FindZoneAtLocation(Pawn->GetActorLocation());
	const UZoneDefinition* Definition = Zone.IsValid() ? Zones->GetZoneDefinition(Zone) : nullptr;
	Talents->SetSurroundings(Definition ? Definition->ZoneTraits : FGameplayTagContainer());
}
