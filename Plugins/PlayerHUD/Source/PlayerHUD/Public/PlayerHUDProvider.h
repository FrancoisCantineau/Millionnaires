#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PlayerHUDProvider.generated.h"

class APawn;
class UPlayerHUDSubsystem;

/**
 * Base of the bridges that feed the HUD: derive from it, override GatherHUD, nothing to register.
 * Called ten times a second with the pawn of the local player.
 */
UCLASS(Abstract)
class PLAYERHUD_API UPlayerHUDProvider : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** Read Pawn, answer with HUD.SetGauge, SetWeapon, SetPrompt... */
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) {}

	UPlayerHUDSubsystem* GetHUD() const;
};
