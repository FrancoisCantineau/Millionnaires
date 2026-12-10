#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ZeroGravityWeaponsBridge.generated.h"

class AActor;

/**
 * PROJECT GLUE between ZeroGravity and WeaponSystem: gives every weapon in the world a Zero Gravity
 * Recoil component (unless its Blueprint has one), so firing while floating pushes you backwards.
 * Disable this plugin and weapons have no recoil in zero gravity.
 */
UCLASS()
class ZEROGRAVITYWEAPONSBRIDGE_API UZeroGravityWeaponsBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleActorSpawned(AActor* Actor);
	static void AddRecoil(AActor* Actor);

	FDelegateHandle SpawnHandle;
};
