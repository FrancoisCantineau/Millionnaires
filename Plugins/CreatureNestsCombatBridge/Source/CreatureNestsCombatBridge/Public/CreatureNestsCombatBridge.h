#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CreatureNestsCombatBridge.generated.h"

struct FDamageData;

/**
 * Weapons -> nests. CombatCore broadcasts every damage it applies (UDamageStatic::OnDamageApplied):
 *  - an impact on a nest actor (bullet, blow) hurts it as Nest.Damage.Impact;
 *  - radial damage (grenade, explosive round) hurts every nest within its radius as
 *    Nest.Damage.Explosion, full at the centre, a quarter at the edge, walls protect.
 * The amount is the weapon's damage (SetByCaller DamageTag of the damage spec, absolute value),
 * else FallbackDamage. Fire weapons: give them a Creature Nest Hazard component (or engine damage
 * with a Creature Nest Damage Type set to Nest.Damage.Fire).
 * Tuning in DefaultGame.ini, section [/Script/CreatureNestsCombatBridge.CreatureNestsCombatBridge].
 */
UCLASS(Config = Game)
class CREATURENESTSCOMBATBRIDGE_API UCreatureNestsCombatBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** SetByCaller tag holding the weapon's damage in the spec (WeaponSystem: Data.Weapon.Damage). */
	UPROPERTY(Config)
	FName DamageTag = TEXT("Data.Weapon.Damage");

	/** Used when the spec has no such value. */
	UPROPERTY(Config)
	float FallbackDamage = 20.f;

	UPROPERTY(Config)
	float ImpactMultiplier = 1.f;

	UPROPERTY(Config)
	float ExplosionMultiplier = 1.f;

private:
	void HandleDamage(const FDamageData& DamageData, AActor* Target, const FVector& Point, bool bRadial);
	float ReadDamage(const FDamageData& DamageData) const;

	FDelegateHandle Handle;
};
