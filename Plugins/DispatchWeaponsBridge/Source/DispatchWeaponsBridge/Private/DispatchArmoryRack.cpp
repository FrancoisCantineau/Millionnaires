#include "DispatchArmoryRack.h"

#include "Dispatch/Core/DispatchSubsystem.h"
#include "DispatchWeaponsBridge.h"
#include "ItemDefinition.h"
#include "Text/GameTextSettings.h"
#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/WeaponBase.h"

#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

#define LOCTEXT_NAMESPACE "DispatchArmoryRack"

ADispatchArmoryRack::ADispatchArmoryRack()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
}

FText ADispatchArmoryRack::GetInteractionDisplayName_Implementation() const
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const UWeaponsManagerComponent* Holder = Player ? Player->FindComponentByClass<UWeaponsManagerComponent>() : nullptr;
	if (const AWeaponBase* Weapon = Holder ? Holder->GetEquippedWeapon() : nullptr)
	{
		return UDispatchWeaponsLibrary::CanStoreWeapon(Weapon)
			? FText::Format(GameText::Get(TEXT("Armory.Prompt.Store"), LOCTEXT("Store", "Leave for the crew: {0}")), Weapon->GetDisplayName())
			: GameText::Get(TEXT("Armory.Prompt.Useless"), LOCTEXT("Useless", "The crew has no use for this"));
	}
	const int32 Best = UDispatchWeaponsLibrary::FindBestWeapon(this);
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this);
	const TArray<FDispatchStockpileItem> Lines = Dispatch ? Dispatch->GetStockpileItems() : TArray<FDispatchStockpileItem>();
	const UItemDefinition* Item = Lines.IsValidIndex(Best) ? Cast<UItemDefinition>(Lines[Best].Item.LoadSynchronous()) : nullptr;
	if (!Item)
	{
		return GameText::Get(TEXT("Armory.Prompt.Empty"), LOCTEXT("Empty", "Empty weapon rack"));
	}
	return FText::Format(GameText::Get(TEXT("Armory.Prompt.Take"), LOCTEXT("Take", "Take: {0}, {1} %")),
		Item->DisplayName, FText::AsNumber(FMath::RoundToInt(Lines[Best].Condition01 * 100.f)));
}

void ADispatchArmoryRack::Interact_Implementation(AActor* Interactor)
{
	UWeaponsManagerComponent* Holder = Interactor ? Interactor->FindComponentByClass<UWeaponsManagerComponent>() : nullptr;
	if (!Holder)
	{
		return;
	}
	if (AWeaponBase* Weapon = Holder->GetEquippedWeapon())
	{
		UDispatchWeaponsLibrary::StoreWeapon(Holder, Weapon);
	}
	else
	{
		UDispatchWeaponsLibrary::TakeWeapon(Holder, UDispatchWeaponsLibrary::FindBestWeapon(this));
	}
}

#undef LOCTEXT_NAMESPACE
