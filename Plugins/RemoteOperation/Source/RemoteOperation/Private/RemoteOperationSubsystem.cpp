#include "RemoteOperationSubsystem.h"

#include "RemoteLinkPortComponent.h"
#include "RemoteOperableComponent.h"
#include "RemoteOperationModule.h"
#include "RemoteOperatorComponent.h"
#include "RemoteRelayComponent.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

URemoteOperationSubsystem* URemoteOperationSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<URemoteOperationSubsystem>() : nullptr;
}

void URemoteOperationSubsystem::RegisterMachine(URemoteOperableComponent* Machine)
{
	Machines.AddUnique(Machine);
}

void URemoteOperationSubsystem::UnregisterMachine(URemoteOperableComponent* Machine)
{
	Machines.Remove(Machine);
}

void URemoteOperationSubsystem::RegisterPort(URemoteLinkPortComponent* Port)
{
	Ports.AddUnique(Port);
}

void URemoteOperationSubsystem::UnregisterPort(URemoteLinkPortComponent* Port)
{
	Ports.Remove(Port);
}

void URemoteOperationSubsystem::RegisterRelay(URemoteRelayComponent* Relay)
{
	Relays.AddUnique(Relay);
}

void URemoteOperationSubsystem::UnregisterRelay(URemoteRelayComponent* Relay)
{
	Relays.Remove(Relay);
}

TArray<URemoteOperableComponent*> URemoteOperationSubsystem::GetMachines() const
{
	TArray<URemoteOperableComponent*> Result;
	for (const TWeakObjectPtr<URemoteOperableComponent>& Machine : Machines)
	{
		if (Machine.IsValid())
		{
			Result.Add(Machine.Get());
		}
	}
	return Result;
}

URemoteOperableComponent* URemoteOperationSubsystem::FindMachine(FName MachineId) const
{
	for (const TWeakObjectPtr<URemoteOperableComponent>& Machine : Machines)
	{
		if (Machine.IsValid() && Machine->GetMachineId() == MachineId)
		{
			return Machine.Get();
		}
	}
	return nullptr;
}

float URemoteOperationSubsystem::SignalFromSource(const FVector& Source, float Range, const FVector& Target, const TArray<const AActor*>& Ignored, float WallLoss) const
{
	const float Distance = FVector::Dist(Source, Target);
	if (Range <= 0.0f || Distance >= Range)
	{
		return 0.0f;
	}
	float Quality = FMath::Sqrt(1.0f - Distance / Range);

	// Walls between: each blocking surface crossed costs WallLoss (at most 4 counted).
	UWorld* World = GetWorld();
	if (World && WallLoss > 0.0f)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(RemoteSignal), false);
		for (const AActor* Actor : Ignored)
		{
			Params.AddIgnoredActor(Actor);
		}
		FVector Start = Source;
		for (int32 Wall = 0; Wall < 4 && Quality > 0.0f; ++Wall)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, Start, Target, ECC_Visibility, Params))
			{
				break;
			}
			Quality *= (1.0f - WallLoss);
			if (AActor* HitActor = Hit.GetActor())
			{
				Params.AddIgnoredActor(HitActor);
			}
			Start = Hit.ImpactPoint + (Target - Hit.ImpactPoint).GetSafeNormal() * 2.0f;
		}
	}
	return FMath::Clamp(Quality, 0.0f, 1.0f);
}

float URemoteOperationSubsystem::ComputeSignal(const URemoteOperableComponent* Machine, const URemoteLinkPortComponent* Port, const TArray<const AActor*>& Ignored) const
{
	const AActor* MachineActor = Machine ? Machine->GetOwner() : nullptr;
	if (!MachineActor)
	{
		return 0.0f;
	}
	TArray<const AActor*> AllIgnored = Ignored;
	AllIgnored.Add(MachineActor);
	const FVector Target = MachineActor->GetActorLocation();

	float Best = 0.0f;
	if (Port && Port->bPowered)
	{
		AllIgnored.Add(Port->GetOwner());
		Best = SignalFromSource(Port->GetComponentLocation(), Machine->RadioRange * Port->RangeMultiplier, Target, AllIgnored, Machine->WallLoss);
	}
	for (const TWeakObjectPtr<URemoteRelayComponent>& Relay : Relays)
	{
		if (Best >= 1.0f)
		{
			break;
		}
		if (Relay.IsValid() && Relay->bPowered)
		{
			TArray<const AActor*> RelayIgnored = AllIgnored;
			RelayIgnored.Add(Relay->GetOwner());
			Best = FMath::Max(Best, SignalFromSource(Relay->GetComponentLocation(), Machine->RadioRange * Relay->RangeMultiplier, Target, RelayIgnored, Machine->WallLoss));
		}
	}
	return Best;
}

void URemoteOperationSubsystem::AddMark(AActor* Actor, float Duration, bool bThreat)
{
	const UWorld* World = GetWorld();
	if (!Actor || !World)
	{
		return;
	}
	const double ExpiresAt = World->GetTimeSeconds() + Duration;
	for (FRemoteMark& Mark : Marks)
	{
		if (Mark.Actor.Get() == Actor)
		{
			Mark.ExpiresAt = FMath::Max(Mark.ExpiresAt, ExpiresAt);
			Mark.bThreat = bThreat;
			return;
		}
	}
	FRemoteMark& Mark = Marks.AddDefaulted_GetRef();
	Mark.Actor = Actor;
	Mark.ExpiresAt = ExpiresAt;
	Mark.bThreat = bThreat;
}

const TArray<FRemoteMark>& URemoteOperationSubsystem::GetMarks()
{
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	Marks.RemoveAll([Now](const FRemoteMark& Mark) { return !Mark.Actor.IsValid() || Mark.ExpiresAt <= Now; });
	return Marks;
}

// ---------------------------------------------------------------------------------------------
// Console
// ---------------------------------------------------------------------------------------------

namespace RemoteOperationConsole
{
	static URemoteOperatorComponent* FindOperator(UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		return Pawn ? Pawn->FindComponentByClass<URemoteOperatorComponent>() : nullptr;
	}

	static URemoteOperableComponent* FindMachineArg(UWorld* World, const TArray<FString>& Args)
	{
		URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(World);
		if (!Subsystem)
		{
			return nullptr;
		}
		if (Args.Num() > 0)
		{
			return Subsystem->FindMachine(FName(*Args[0]));
		}
		const TArray<URemoteOperableComponent*> All = Subsystem->GetMachines();
		return All.Num() > 0 ? All[0] : nullptr;
	}

	static FAutoConsoleCommandWithWorldAndArgs ListCommand(TEXT("remote.list"),
		TEXT("Lists remote machines: id, state, battery, integrity, signal."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(World);
			if (!Subsystem)
			{
				return;
			}
			for (URemoteOperableComponent* Machine : Subsystem->GetMachines())
			{
				UE_LOG(LogRemoteOperation, Display, TEXT("%s  %s  battery %.0f%%  integrity %.0f%%  signal %.2f  docked %d"),
					*Machine->GetMachineId().ToString(), *UEnum::GetValueAsString(Machine->GetState()),
					Machine->GetBattery() * 100.0f, Machine->GetIntegrity01() * 100.0f, Machine->GetSignal(), Machine->IsDocked() ? 1 : 0);
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs LinkCommand(TEXT("remote.link"),
		TEXT("remote.link [MachineId]: drives a machine without port nor controller (debug)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			URemoteOperatorComponent* Operator = FindOperator(World);
			URemoteOperableComponent* Machine = FindMachineArg(World, Args);
			if (!Operator || !Machine)
			{
				UE_LOG(LogRemoteOperation, Warning, TEXT("remote.link: %s"), !Operator ? TEXT("the player has no Remote Operator component") : TEXT("machine not found (remote.list)"));
				return;
			}
			Operator->DebugLink(Machine);
		}));

	static FAutoConsoleCommandWithWorldAndArgs UnlinkCommand(TEXT("remote.unlink"),
		TEXT("Unplugs the player's controller."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (URemoteOperatorComponent* Operator = FindOperator(World))
			{
				Operator->Unplug(ERemoteUnlinkReason::Player);
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs ViewCommand(TEXT("remote.view"),
		TEXT("Toggles screen / direct view while driving."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (URemoteOperatorComponent* Operator = FindOperator(World))
			{
				Operator->ToggleView();
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs BatteryCommand(TEXT("remote.battery"),
		TEXT("remote.battery <MachineId> <0-1>: sets a machine's battery."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			URemoteOperableComponent* Machine = FindMachineArg(World, Args);
			if (Machine && Args.Num() > 1)
			{
				Machine->SetBattery(FCString::Atof(*Args[1]));
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs DamageCommand(TEXT("remote.damage"),
		TEXT("remote.damage <MachineId> <amount>: damages a machine."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			URemoteOperableComponent* Machine = FindMachineArg(World, Args);
			if (Machine)
			{
				Machine->ApplyHit(Args.Num() > 1 ? FCString::Atof(*Args[1]) : 10.0f);
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs RecoverCommand(TEXT("remote.recover"),
		TEXT("remote.recover <MachineId>: puts a machine back on its dock and repairs it."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			URemoteOperableComponent* Machine = FindMachineArg(World, Args);
			if (Machine)
			{
				Machine->Recover(nullptr);
				Machine->Repair();
			}
		}));
}
