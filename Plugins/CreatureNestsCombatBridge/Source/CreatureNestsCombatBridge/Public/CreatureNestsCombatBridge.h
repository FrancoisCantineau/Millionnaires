#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CreatureNestsCombatBridge.generated.h"

class ACreatureNestActor;
struct FDamageData;
struct FEventContext;

/**
 * Weapons -> nests. CombatCore broadcasts every damage it applies (UDamageStatic::OnDamageApplied):
 *  - an impact on a nest actor (bullet, blow) hurts it as Nest.Damage.Impact;
 *  - radial damage (grenade, explosive round) hurts every nest within its radius as
 *    Nest.Damage.Explosion, full at the centre, a quarter at the edge, walls protect.
 * The amount is the weapon's damage (SetByCaller DamageTag of the damage spec, absolute value),
 * else FallbackDamage.
 *  - a weapon hit announced on the event bus (WeaponHitEvent) with FireKind among its damage kinds
 *    also hurts the nest as Nest.Damage.Fire. Other fire sources: a Creature Nest Hazard component,
 *    or engine damage with a Creature Nest Damage Type set to Nest.Damage.Fire.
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

	/** Bus event of a weapon hit (WeaponSystem: Payload = target, Magnitude = damage, damage kinds in the tags). */
	UPROPERTY(Config)
	FName WeaponHitEvent = TEXT("Event.Weapon.Hit");

	/** Damage kind of weapons that burn. None = fire weapons only count as impacts. */
	UPROPERTY(Config)
	FName FireKind = TEXT("Damage.Kind.Fire");

	UPROPERTY(Config)
	float FireMultiplier = 1.f;

private:
	void HandleWeaponHit(const FEventContext& Context);
	static ACreatureNestActor* FindNest(AActor* Target);
	void HandleDamage(const FDamageData& DamageData, AActor* Target, const FVector& Point, bool bRadial);
	float ReadDamage(const FDamageData& DamageData) const;

	FDelegateHandle Handle;
	FDelegateHandle WeaponHitHandle;
	FGameplayTag WeaponHitTag;
};
