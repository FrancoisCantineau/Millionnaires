#include "DispatchZoneScout.h"

#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"
#include "ZoneDefinition.h"
#include "ZoneResourceSubsystem.h"

#define LOCTEXT_NAMESPACE "DispatchZoneBridge"

bool UDispatchZoneScout::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UDispatchZoneScout::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(CheckTimer, this, &UDispatchZoneScout::CheckPlayerZone, 1.f, true);
}

void UDispatchZoneScout::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CheckTimer);
	}
	Super::Deinitialize();
}

void UDispatchZoneScout::CheckPlayerZone()
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UZoneResourceSubsystem* Zones = GameInstance ? GameInstance->GetSubsystem<UZoneResourceSubsystem>() : nullptr;
	const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	if (!Zones || !Pawn)
	{
		return;
	}
	const FGameplayTag Zone = Zones->FindZoneAtLocation(Pawn->GetActorLocation());
	if (Zone == LastZone)
	{
		return;
	}
	LastZone = Zone;
	const UZoneDefinition* Definition = Zone.IsValid() ? Zones->GetZoneDefinition(Zone) : nullptr;
	if (!Definition || Zones->IsZoneKnown(Definition->ZoneTag))
	{
		return;
	}
	Zones->MarkZoneKnown(Definition->ZoneTag);
	if (UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this))
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Zone"), Definition->GetDisplayNameOrTag());
		Dispatch->AddLog(FGuid(), NAME_None, FText::Format(GameText::Get(TEXT("DispatchZone.Log.Discovered"),
			LOCTEXT("Log.Discovered", "{Zone}: added to the map. The crew can be sent there.")), Args), DispatchTags::Log_Report);
	}
}

#undef LOCTEXT_NAMESPACE
