#include "PacingCombatBridge.h"

#include "Engine/World.h"
#include "FunctionLibrary/HealthLibrary.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "PacingDirectorSubsystem.h"

namespace PacingCombatBridgePrivate
{
	const FName Source(TEXT("Health"));
	constexpr float CheckSeconds = 1.f;
}

bool UPacingCombatBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UPacingCombatBridge::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPacingCombatBridge, STATGROUP_Tickables);
}

void UPacingCombatBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPacingDirectorSubsystem* Pacing = Collection.InitializeDependency<UPacingDirectorSubsystem>();
	Super::Initialize(Collection);
	Director = Pacing;
}

void UPacingCombatBridge::Deinitialize()
{
	Director.Reset();
	Super::Deinitialize();
}

void UPacingCombatBridge::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	CheckLeft -= DeltaTime;
	UPacingDirectorSubsystem* Pacing = Director.Get();
	if (CheckLeft > 0.f || !Pacing)
	{
		return;
	}
	CheckLeft = PacingCombatBridgePrivate::CheckSeconds;

	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Player = PC ? PC->GetPawn() : nullptr;
	float Current = 0.f;
	float Max = 0.f;
	float Strain = 0.f;
	if (Player && UHealthLibrary::GetHealth(Player, Current, Max) && Max > 0.f)
	{
		Strain = FMath::Clamp(1.f - Current / Max / FMath::Max(0.01f, WoundedRatio), 0.f, 1.f);
	}
	Pacing->SetStrain(PacingCombatBridgePrivate::Source, Strain);
}
