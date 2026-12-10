#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "DispatchGearDefinition.generated.h"

class UTexture2D;

/**
 * What a piece of gear does for a crew member sent on a mission. Used directly by
 * UDispatchGearDefinition and, through the inventory bridge, by any inventory item carrying a
 * gear fragment (a weapon item gives its Dispatch stats this way).
 */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchGearStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Gear")
	FText DisplayName;

	/** Dispatch.Gear.Weapon.Pistol, Dispatch.Gear.Armor, Dispatch.Gear.Tool... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Gear")
	FGameplayTag GearTag;

	/** Points added to the carrier's skills (0..10 scale). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Gear")
	TMap<EDispatchMissionSkill, int32> SkillBonus10;

	/** Flat bonus to the mission success chance (0.05 = +5 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Gear", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float SuccessBonus01 = 0.f;

	/** Cuts the damage taken by the carrier (0.3 = -30 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Gear", meta = (ClampMin = "0.0", ClampMax = "0.9"))
	float Protection01 = 0.f;

	/** Firepower: lowers the chance and the harm of combat encounters for the whole team. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Gear", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CombatPower01 = 0.f;

	/** Extra units the carrier can bring back (bags, cart). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Gear", meta = (ClampMin = "0.0"))
	float CarryBonus = 0.f;

	/** Condition lost by just going out (0.05 = 20 missions of life). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Gear", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WearPerMission01 = 0.05f;

	/** Condition lost each time the gear is used in an encounter (a weapon firing, armour taking a hit). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Gear", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WearPerEncounter01 = 0.1f;

	/** Chance per encounter to jam / break outright (weapons with little ammo, old gear). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Gear", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BreakChancePerEncounter01 = 0.f;

	/** Lost with the carrier when he goes missing (otherwise it can be found with him). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Gear")
	bool bLostWithCarrier = true;
};

/** A piece of gear that only exists for the Dispatch (no inventory item behind it). */
UCLASS(BlueprintType)
class DISPATCH_API UDispatchGearDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Gear")
	TObjectPtr<UTexture2D> Icon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Gear", meta = (ShowOnlyInnerProperties))
	FDispatchGearStats Stats;
};
