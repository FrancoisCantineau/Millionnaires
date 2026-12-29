#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDWeaponsBridge.generated.h"

class AWeaponBase;
class UWeaponsManagerComponent;

/**
 * The weapon in the hands of the Weapons Manager: name, rounds in it and in the bag, wear in words and
 * as a thin bar. Jammed, broken and empty stay on screen. A weapon that goes straight to the back (another one is
 * in hand) is announced in one line.
 */
UCLASS()
class PLAYERHUDWEAPONSBRIDGE_API UPlayerHUDWeaponsBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

protected:
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) override;

private:
	void AnnounceStowed(UPlayerHUDSubsystem& HUD, const APawn& Pawn, const UWeaponsManagerComponent* Manager);

	double LastCheckTime = 0.0;

	/** What this body carried at the last look. */
	TWeakObjectPtr<const APawn> KnownPawn;
	TArray<TWeakObjectPtr<AWeaponBase>> Known;
};
