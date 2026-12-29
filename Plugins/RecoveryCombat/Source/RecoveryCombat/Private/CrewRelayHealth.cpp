#include "CrewRelayHealth.h"

#include "CrewRelaySubsystem.h"
#include "Engine/World.h"
#include "FunctionLibrary/HealthLibrary.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

bool UCrewRelayHealth::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UCrewRelayHealth::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(&InWorld))
	{
		Relay->OnCrewRelay.AddUniqueDynamic(this, &UCrewRelayHealth::HandleRelay);
	}
}

void UCrewRelayHealth::HandleRelay(FName DownCrewId, FName NewCrewId)
{
	// The pawn has just been possessed: let its attributes get their starting values first.
	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, NewCrewId]()
	{
		ApplyHealth(NewCrewId);
	}));
}

void UCrewRelayHealth::ApplyHealth(FName CrewId)
{
	const UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(this);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	float Current = 0.f;
	float Max = 0.f;
	if (!Relay || !Pawn || !UHealthLibrary::GetHealth(Pawn, Current, Max) || Max <= 0.f)
	{
		return;
	}
	const float Target = Max * FMath::Clamp(Relay->GetMemberHealth01(CrewId), MinHealth01, 1.f);
	if (Target < Current)
	{
		UHealthLibrary::ModifyHealth(Pawn, Target - Current);
	}
}
