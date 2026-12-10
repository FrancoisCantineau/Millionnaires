#include "RemoteAbility.h"

#include "RemoteOperableComponent.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"

void URemoteAbility::Initialize(URemoteOperableComponent* InMachine)
{
	Machine = InMachine;
	ReadyAt = 0.0;
}

UWorld* URemoteAbility::GetWorld() const
{
	if (const URemoteOperableComponent* M = Machine.Get())
	{
		return M->GetWorld();
	}
	// Class default objects and assets have no world.
	if (HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject))
	{
		return nullptr;
	}
	const UObject* Outer = GetOuter();
	return Outer ? Outer->GetWorld() : nullptr;
}

APawn* URemoteAbility::GetMachinePawn() const
{
	const URemoteOperableComponent* M = Machine.Get();
	return M ? M->GetPawn() : nullptr;
}

FText URemoteAbility::GetLabel() const
{
	return DisplayName.IsEmpty() ? GetDefaultLabel() : DisplayName;
}

FText URemoteAbility::GetDefaultLabel() const
{
	return GetClass()->GetDisplayNameText();
}

void URemoteAbility::GetViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
	float FOV = 90.0f;
	if (const URemoteOperableComponent* M = Machine.Get())
	{
		M->GetViewPoint(OutLocation, OutRotation, FOV);
		return;
	}
	OutLocation = FVector::ZeroVector;
	OutRotation = FRotator::ZeroRotator;
}

void URemoteAbility::Press()
{
	const UWorld* World = GetWorld();
	if (!World || World->GetTimeSeconds() < ReadyAt)
	{
		return;
	}
	URemoteOperableComponent* M = Machine.Get();
	if (!M || (BatteryCost > 0.0f && M->BatterySeconds > 0.0f && M->GetBattery() * M->BatterySeconds < BatteryCost))
	{
		return;
	}

	bCommitThisPress = true;
	OnPressed();
	K2_OnPressed();
	if (bCommitThisPress)
	{
		Commit();
	}
}

void URemoteAbility::Commit()
{
	const UWorld* World = GetWorld();
	URemoteOperableComponent* M = Machine.Get();
	if (!World || !M)
	{
		return;
	}
	ReadyAt = World->GetTimeSeconds() + Cooldown;
	if (BatteryCost > 0.0f && M->BatterySeconds > 0.0f)
	{
		M->SetBattery(M->GetBattery() - BatteryCost / M->BatterySeconds);
	}
}

void URemoteAbility::Release()
{
	OnReleased();
	K2_OnReleased();
}

void URemoteAbility::Tick(float DeltaTime)
{
	OnTick(DeltaTime);
	K2_OnTick(DeltaTime);
}

void URemoteAbility::Shutdown()
{
	OnShutdown();
}
