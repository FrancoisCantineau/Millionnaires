#include "PacingZoneBridge.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "PacingDirectorSubsystem.h"
#include "ZoneResourceSubsystem.h"

namespace PacingZoneBridgePrivate
{
	constexpr float CheckSeconds = 1.f;
}

bool UPacingZoneBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UPacingZoneBridge::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPacingZoneBridge, STATGROUP_Tickables);
}

void UPacingZoneBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPacingDirectorSubsystem* Pacing = Collection.InitializeDependency<UPacingDirectorSubsystem>();
	Super::Initialize(Collection);
	Director = Pacing;
}

void UPacingZoneBridge::Deinitialize()
{
	Director.Reset();
	Super::Deinitialize();
}

void UPacingZoneBridge::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	CheckLeft -= DeltaTime;
	if (CheckLeft > 0.f)
	{
		return;
	}
	CheckLeft = PacingZoneBridgePrivate::CheckSeconds;

	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	const UZoneResourceSubsystem* Zones = GI ? GI->GetSubsystem<UZoneResourceSubsystem>() : nullptr;
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Player = PC ? PC->GetPawn() : nullptr;
	UPacingDirectorSubsystem* Pacing = Director.Get();
	if (!Zones || !Player || !Pacing)
	{
		return;
	}
	const FGameplayTag Zone = Zones->FindZoneAtLocation(Player->GetActorLocation());
	Pacing->SetRefuge(Zone.IsValid() && Zone.MatchesAny(RefugeZones));
}
