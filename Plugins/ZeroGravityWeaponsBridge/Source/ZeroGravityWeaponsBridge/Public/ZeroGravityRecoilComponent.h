#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ZeroGravityRecoilComponent.generated.h"

class APawn;

/**
 * On a weapon: each attack pushes its floating holder backwards, opposite to where it aims.
 * Added at spawn by UZeroGravityWeaponsBridge to every weapon that has none; add it to a weapon
 * Blueprint yourself to tune that weapon (a shotgun as an emergency thruster, a pistol barely).
 * Does nothing while the holder stands in gravity.
 */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent, DisplayName = "Zero Gravity Recoil"))
class ZEROGRAVITYWEAPONSBRIDGE_API UZeroGravityRecoilComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UZeroGravityRecoilComponent();

	/** Speed added per attack (cm/s). Below 0: from the weapon data (damage x projectiles x SpeedPerDamage). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zero Gravity")
	float RecoilSpeed = -1.0f;

	/** Automatic recoil: cm/s per point of damage of one attack (all projectiles). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zero Gravity", meta = (ClampMin = "0.0"))
	float SpeedPerDamage = 0.8f;

	/** Automatic recoil bounds (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zero Gravity")
	FVector2D AutoRecoilRange = FVector2D(15.0f, 260.0f);

	/** Recoil of one attack of this weapon (cm/s). */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	float GetRecoilSpeed() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleAttackPerformed();

	/** The pawn holding the weapon (its owner, or the owner's owner). */
	APawn* FindHolder() const;
};
