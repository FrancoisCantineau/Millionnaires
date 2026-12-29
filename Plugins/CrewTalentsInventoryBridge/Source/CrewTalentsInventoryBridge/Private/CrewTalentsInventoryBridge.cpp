#include "CrewTalentsInventoryBridge.h"

#include "CrewTalentsSubsystem.h"
#include "CrewTalentsTags.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InventoryComponent.h"
#include "TimerManager.h"

bool UCrewTalentsInventoryBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCrewTalentsInventoryBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UCrewTalentsInventoryBridge::Refresh), 1.f, true, 0.5f);
}

void UCrewTalentsInventoryBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	Super::Deinitialize();
}

void UCrewTalentsInventoryBridge::Refresh()
{
	const UWorld* World = GetWorld();
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (UInventoryComponent* Bag = Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr)
	{
		const float Carry = UCrewTalentsSubsystem::PawnStat(Pawn, CrewTalentsTags::Stat_Carry);
		Bag->SetExtraSlots(FMath::RoundToInt(Bag->NumSlots * (Carry - 1.f)));
	}
}
