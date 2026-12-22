#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "OrganicGrowthWeaponsBridge.generated.h"

struct FEventContext;

/** Project Settings > Game > Organic Growth: Weapons. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Organic Growth: Weapons"))
class ORGANICGROWTHWEAPONSBRIDGE_API UOrganicGrowthWeaponsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UOrganicGrowthWeaponsSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Weapon damage kind (Damage.Kind.*) -> growth damage kind (Growth.Damage.*). The first kind of
	 *  the weapon found here is used. */
	UPROPERTY(Config, EditAnywhere, Category = "Damage")
	TMap<FGameplayTag, FGameplayTag> KindMapping;

	/** Kind used by a melee weapon that lists no damage kind. */
	UPROPERTY(Config, EditAnywhere, Category = "Damage", meta = (Categories = "Growth.Damage"))
	FGameplayTag DefaultMeleeKind;

	/** Kind used by a ranged weapon that lists no damage kind. */
	UPROPERTY(Config, EditAnywhere, Category = "Damage", meta = (Categories = "Growth.Damage"))
	FGameplayTag DefaultRangedKind;

	/** Growth damage = weapon base damage x this (growth health is ~100 for an obstruction). */
	UPROPERTY(Config, EditAnywhere, Category = "Damage", meta = (ClampMin = "0.0"))
	float DamageScale = 1.f;

	/** Extra durability lost by a weapon each time it cuts growth (sap, fibres). 0 = none. */
	UPROPERTY(Config, EditAnywhere, Category = "Wear", meta = (ClampMin = "0.0"))
	float WearPerCut = 1.5f;
};

/**
 * PROJECT GLUE between OrganicGrowth and WeaponSystem: every Event.Weapon.Hit whose target is
 * growth (an obstruction, a heart, a breach's rim) hurts it with the kind matching the weapon
 * (KindMapping), and a weapon that cuts growth wears faster (UWeaponDurabilityComponent::Wear).
 * Disable this plugin and weapons pass through the growth harmlessly (the torch still burns it).
 */
UCLASS()
class ORGANICGROWTHWEAPONSBRIDGE_API UOrganicGrowthWeaponsBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void HandleWeaponHit(const FEventContext& Context);
	FGameplayTag ResolveKind(const FGameplayTagContainer& WeaponTags) const;

	FDelegateHandle HitHandle;
};
