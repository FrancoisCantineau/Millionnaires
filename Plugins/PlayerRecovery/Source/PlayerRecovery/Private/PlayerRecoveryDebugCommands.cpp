// Console commands to test the crew relay and the infirmary wake-up (not in shipping builds).
//   crew.down        the controlled crew member goes down (relay if allowed, else wake up)
//   crew.allow 0|1   force the relay allowed (as if a mission were running)
//   crew.carry       picks up the closest downed body (needs a Body Carrier component)
//   crew.drop        drops the carried body (saved if close to an infirmary recovery point)
//   crew.wakeup      black out and wake up at the best recovery point

#include "BodyCarrierComponent.h"
#include "CrewRelaySubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "RecoveryComponent.h"

#if !UE_BUILD_SHIPPING

namespace PlayerRecoveryDebug
{
	static APawn* GetPlayerPawn(UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		return PC ? PC->GetPawn() : nullptr;
	}
}

static FAutoConsoleCommandWithWorldAndArgs GCrewDownCmd(
	TEXT("crew.down"),
	TEXT("The controlled crew member goes down: crew relay if allowed, else infirmary wake-up."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		APawn* Pawn = PlayerRecoveryDebug::GetPlayerPawn(World);
		UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(World);
		if (Pawn && Relay && Relay->HandlePlayerDown(Pawn))
		{
			return;
		}
		if (URecoveryComponent* Recovery = Pawn ? Pawn->FindComponentByClass<URecoveryComponent>() : nullptr)
		{
			Recovery->StartRecovery();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GCrewAllowCmd(
	TEXT("crew.allow"),
	TEXT("crew.allow 0|1: allows the crew relay as if a mission were running."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(World))
		{
			Relay->SetRelayAllowed(TEXT("Console"), Args.Num() == 0 || Args[0] != TEXT("0"));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GCrewCarryCmd(
	TEXT("crew.carry"),
	TEXT("Picks up the closest downed crew body."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		APawn* Pawn = PlayerRecoveryDebug::GetPlayerPawn(World);
		if (UBodyCarrierComponent* Carrier = Pawn ? Pawn->FindComponentByClass<UBodyCarrierComponent>() : nullptr)
		{
			Carrier->PickUpBody(Carrier->FindBodyInReach());
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GCrewDropCmd(
	TEXT("crew.drop"),
	TEXT("Drops the carried body (saved near an infirmary recovery point)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		APawn* Pawn = PlayerRecoveryDebug::GetPlayerPawn(World);
		if (UBodyCarrierComponent* Carrier = Pawn ? Pawn->FindComponentByClass<UBodyCarrierComponent>() : nullptr)
		{
			Carrier->DropBody();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GCrewWakeUpCmd(
	TEXT("crew.wakeup"),
	TEXT("Black out and wake up at the best recovery point."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		APawn* Pawn = PlayerRecoveryDebug::GetPlayerPawn(World);
		if (URecoveryComponent* Recovery = Pawn ? Pawn->FindComponentByClass<URecoveryComponent>() : nullptr)
		{
			Recovery->StartRecovery();
		}
	}));

#endif
