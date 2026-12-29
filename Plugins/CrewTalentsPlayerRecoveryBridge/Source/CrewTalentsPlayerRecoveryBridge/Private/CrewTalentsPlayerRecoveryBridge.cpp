#include "CrewTalentsPlayerRecoveryBridge.h"

#include "BodyCarrierComponent.h"
#include "CrewRelaySubsystem.h"
#include "CrewTalentsSubsystem.h"
#include "CrewTalentsTags.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "RecoveryPoint.h"
#include "TimerManager.h"

bool UCrewTalentsPlayerRecoveryBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCrewTalentsPlayerRecoveryBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UCrewTalentsPlayerRecoveryBridge::Refresh), 0.5f, true, 0.1f);
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(&InWorld))
	{
		Relay->OnBodyRecovered.AddDynamic(this, &UCrewTalentsPlayerRecoveryBridge::HandleBodyRecovered);
	}
}

void UCrewTalentsPlayerRecoveryBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(GetWorld()))
	{
		Relay->OnBodyRecovered.RemoveDynamic(this, &UCrewTalentsPlayerRecoveryBridge::HandleBodyRecovered);
	}
	if (UCrewTalentsSubsystem* Talents = UCrewTalentsSubsystem::Get(GetWorld()))
	{
		Talents->SetControlled(NAME_None, nullptr);
	}
	Super::Deinitialize();
}

void UCrewTalentsPlayerRecoveryBridge::Refresh()
{
	const UWorld* World = GetWorld();
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	const UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(World);
	UCrewTalentsSubsystem* Talents = UCrewTalentsSubsystem::Get(World);
	if (!Pawn || !Relay || !Talents)
	{
		return;
	}
	Talents->SetControlled(Relay->GetControlledCrewId(), Pawn);

	if (UBodyCarrierComponent* Carrier = Pawn->FindComponentByClass<UBodyCarrierComponent>())
	{
		const UBodyCarrierComponent* Usual = CastChecked<UBodyCarrierComponent>(Carrier->GetArchetype());
		Carrier->CarrySpeedMultiplier = FMath::Clamp(Usual->CarrySpeedMultiplier * Talents->GetPawnStat(Pawn, CrewTalentsTags::Stat_Carry), 0.2f, 0.95f);
	}
}

void UCrewTalentsPlayerRecoveryBridge::HandleBodyRecovered(FName CrewId, const FText& /*DisplayName*/, ARecoveryPoint* /*Point*/)
{
	const UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(GetWorld());
	UCrewTalentsSubsystem* Talents = UCrewTalentsSubsystem::Get(GetWorld());
	if (Relay && Talents)
	{
		Talents->AddBond(CrewId, Relay->GetControlledCrewId(), RescueBond);
		Talents->Injure(CrewId, FMath::Rand());
	}
}
