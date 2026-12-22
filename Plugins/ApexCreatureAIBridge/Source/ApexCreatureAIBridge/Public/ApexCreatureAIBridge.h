#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "ApexCreatureAIBridge.generated.h"

class APawn;
class UApexCreatureSubsystem;
class UCreatureBehavior;
enum class EApexPhase : uint8;
struct FCreatureSpotQuery;
struct FDamageData;
struct FEventContext;

/**
 * Apex creature <-> creature AI and combat:
 *  - it appears on the navmesh, out of the player's sight behind a wall, with a real path to the player;
 *  - other creatures lie low around it: they stop hunting, attacking and luring (CowRadius), and the
 *    director's aggression drops. The sudden calm is its best announcement;
 *  - its attack that lands (Event.Threat.Attack) becomes UApexCreatureSubsystem::NotifyTouched;
 *  - weapons wear its will down: RepelDamage in one visit drives it off. Its body cannot be killed
 *    before that (health refilled), and its death by any other mean only ends the visit.
 * Its behaviours: Seek Light and Drain Touch, to put on its archetype.
 * Tuning in DefaultGame.ini, section [/Script/ApexCreatureAIBridge.ApexCreatureAIBridge].
 */
UCLASS(Config = Game)
class APEXCREATUREAIBRIDGE_API UApexCreatureAIBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Creatures this close to it (or to the player during the omens) lie low (cm). 0 = never. */
	UPROPERTY(Config)
	float CowRadius = 5000.f;

	/** Added to the director's aggression while it is near (negative = calmer). */
	UPROPERTY(Config)
	float AggressionBoost = -0.6f;

	/** Weapon damage that drives it off. */
	UPROPERTY(Config)
	float RepelDamage = 300.f;

	/** SetByCaller tag holding the weapon's damage in the spec (WeaponSystem: Data.Weapon.Damage). */
	UPROPERTY(Config)
	FName DamageTag = TEXT("Data.Weapon.Damage");

	/** Used when the spec has no such value. */
	UPROPERTY(Config)
	float FallbackDamage = 20.f;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	bool FindAppearSpot(UWorld& World, APawn& Player, FVector& OutFeet) const;
	void HandlePhase(EApexPhase OldPhase, EApexPhase NewPhase);
	void HandleAttack(const FEventContext& Context);
	void HandleDamage(const FDamageData& DamageData, AActor* Target, const FVector& Point, bool bRadial);
	float ReadDamage(const FDamageData& DamageData) const;
	void Refresh();
	void Cow(const FVector& Center, const APawn* ApexPawn);
	void ReleaseAll();

	TWeakObjectPtr<UApexCreatureSubsystem> Apex;
	/** Behaviours switched off here, to switch back on. */
	TSet<TWeakObjectPtr<UCreatureBehavior>> Cowed;
	FDelegateHandle PhaseHandle;
	FDelegateHandle DamageHandle;
	FDelegateHandle AttackHandle;
	FTimerHandle RefreshTimer;
};
