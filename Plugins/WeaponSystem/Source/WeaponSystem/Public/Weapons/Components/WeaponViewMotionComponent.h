#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WeaponViewMotionComponent.generated.h"

class AWeaponBase;

/**
 * Moves a held weapon by code, for a game without weapon animations: it comes up when drawn, kicks when it
 * shoots, swings when it strikes, draws back while charging, goes down to reload and shakes when jammed.
 * Works on the weapon actor's relative transform around its rest placement (SetRest, given when the weapon
 * is attached). Present on data weapons; Strength 0 switches it off (a game with real animations).
 */
UCLASS(ClassGroup = (Weapon), meta = (BlueprintSpawnableComponent, DisplayName = "Weapon View Motion"))
class WEAPONSYSTEM_API UWeaponViewMotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponViewMotionComponent();

	/** Scales every movement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0"))
	float Strength = 1.f;

	/** Backward kick of a shot (cm) and muzzle climb (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion")
	float KickDistance = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion")
	float KickPitch = 7.f;

	/** Seconds a strike takes to come back after the blow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion", meta = (ClampMin = "0.05"))
	float SwingRecovery = 0.35f;

	/** Seconds to raise the weapon when it is drawn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion", meta = (ClampMin = "0"))
	float DrawTime = 0.35f;

	/** The placement everything moves around; also plays the draw movement. */
	void SetRest(const FTransform& InRest);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleStrikeStarted(float StrikeDelay);
	UFUNCTION()
	void HandleAttack();
	UFUNCTION()
	void HandleJammed();

	bool IsMelee() const;

	UPROPERTY()
	TObjectPtr<AWeaponBase> Weapon = nullptr;

	FTransform Rest;
	bool bHasRest = false;
	float Kick = 0.f;
	float DrawLeft = 0.f;
	float ReloadAlpha = 0.f;
	float ShakeLeft = 0.f;
	/** Swing: seconds since the trigger, seconds until the blow. Negative time = no swing. */
	float SwingTime = -1.f;
	float SwingDelay = 0.f;
};
