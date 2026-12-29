#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewTalentsWeaponsBridge.generated.h"

/**
 * PROJECT GLUE between CrewTalents and WeaponSystem: how the player's crew member handles the weapon in their hands.
 * Disable this plugin: everybody shoots the same.
 */
UCLASS()
class CREWTALENTSWEAPONSBRIDGE_API UCrewTalentsWeaponsBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Refresh();

	FTimerHandle RefreshTimer;
};
