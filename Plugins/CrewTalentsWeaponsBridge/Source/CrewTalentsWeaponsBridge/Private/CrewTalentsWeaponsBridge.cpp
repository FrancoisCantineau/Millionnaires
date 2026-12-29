#include "CrewTalentsWeaponsBridge.h"

#include "CrewTalentsSubsystem.h"
#include "CrewTalentsTags.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/WeaponBase.h"

bool UCrewTalentsWeaponsBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCrewTalentsWeaponsBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UCrewTalentsWeaponsBridge::Refresh), 0.25f, true, 0.25f);
}

void UCrewTalentsWeaponsBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	Super::Deinitialize();
}

void UCrewTalentsWeaponsBridge::Refresh()
{
	const UWorld* World = GetWorld();
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	const UWeaponsManagerComponent* Weapons = Pawn ? Pawn->FindComponentByClass<UWeaponsManagerComponent>() : nullptr;
	if (AWeaponBase* Weapon = Weapons ? Weapons->GetEquippedWeapon() : nullptr)
	{
		Weapon->SetHandling(1.f / FMath::Max(0.1f, UCrewTalentsSubsystem::PawnStat(Pawn, CrewTalentsTags::Stat_Aim)),
			1.f / FMath::Max(0.1f, UCrewTalentsSubsystem::PawnStat(Pawn, CrewTalentsTags::Stat_ReloadSpeed)));
	}
}
