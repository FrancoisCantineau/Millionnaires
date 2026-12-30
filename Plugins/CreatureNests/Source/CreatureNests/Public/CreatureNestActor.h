#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "CreatureNestDefinition.h"
#include "CreatureNestActor.generated.h"

class ACreatureNestSite;
class APawn;
class UStaticMeshComponent;
struct FCreatureNestState;
struct FCreatureNestHit;

/**
 * What the player sees of a nest: spawned by its site, scaled with growth, hurt by any damage
 * (engine Apply Damage, ApplyNestDamage, hazards, bridges), finds itself when the player looks at
 * it, and lets creatures out (out of sight, or at once as defenders when hurt).
 * Make a Blueprint child for the look: OnNestUpdated / OnNestHurt / OnNestDestroyed /
 * OnCreatureReleased (pulsing material, burning FX, screams).
 */
UCLASS(Blueprintable)
class CREATURENESTS_API ACreatureNestActor : public AActor
{
	GENERATED_BODY()

public:
	ACreatureNestActor();

	/** Hurts the nest (Amount before its multiplier for DamageKind). */
	UFUNCTION(BlueprintCallable, Category = "Nest")
	void ApplyNestDamage(float Amount, FGameplayTag DamageKind, AActor* DamageInstigator = nullptr);

	UFUNCTION(BlueprintPure, Category = "Nest")
	FGuid GetNestId() const { return NestId; }

	UFUNCTION(BlueprintPure, Category = "Nest")
	UCreatureNestDefinition* GetDefinition() const { return Definition; }

	UFUNCTION(BlueprintPure, Category = "Nest")
	ACreatureNestSite* GetSite() const { return Site.Get(); }

	UFUNCTION(BlueprintPure, Category = "Nest")
	ECreatureNestStage GetStage() const { return Stage; }

	UFUNCTION(BlueprintPure, Category = "Nest")
	float GetGrowth() const { return Growth; }

	UFUNCTION(BlueprintPure, Category = "Nest")
	float GetHealth01() const { return Health01; }

	UFUNCTION(BlueprintPure, Category = "Nest")
	bool IsDying() const { return bDying; }

	/** Creatures of this nest still alive. */
	UFUNCTION(BlueprintPure, Category = "Nest")
	int32 GetAliveCreatureCount() const;

	/** Point measured by light bridges (slightly above the root). */
	UFUNCTION(BlueprintPure, Category = "Nest")
	FVector GetSensePoint() const;

	/** Lets a creature out now if the nest can (MaxAlive). Returns it. */
	UFUNCTION(BlueprintCallable, Category = "Nest")
	APawn* ReleaseCreature();

	/** Called by the site. */
	void InitNest(ACreatureNestSite* InSite, const FCreatureNestState& Nest);
	void ApplyState(const FCreatureNestState& Nest);
	void NotifyHurt(const FCreatureNestHit& Hit);
	void NotifyKilled(FGameplayTag DamageKind);

	//~ AActor
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Nest")
	void OnNestUpdated(ECreatureNestStage NewStage, float NewGrowth, float NewHealth01);

	UFUNCTION(BlueprintImplementableEvent, Category = "Nest")
	void OnNestHurt(float Damage, FGameplayTag DamageKind, FVector HitLocation);

	UFUNCTION(BlueprintImplementableEvent, Category = "Nest")
	void OnNestDestroyed(FGameplayTag DamageKind);

	UFUNCTION(BlueprintImplementableEvent, Category = "Nest")
	void OnCreatureReleased(APawn* Creature, bool bAsDefender);

	UFUNCTION(BlueprintImplementableEvent, Category = "Nest")
	void OnNestDiscovered();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Nest")
	TObjectPtr<USceneComponent> SceneRoot;

	/** Uses the definition's mesh when it has one. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Nest")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Seconds the dead nest stays (death FX) before it is removed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nest", meta = (ClampMin = "0.0"))
	float DeathLingerSeconds = 4.f;

	/** Hide the body as soon as it dies (off: the Blueprint shrinks or burns it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nest")
	bool bHideBodyOnDeath = true;

	/** Seconds to blend the body's scale to a new growth. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nest", meta = (ClampMin = "0.0"))
	float ScaleBlendSeconds = 2.f;

	virtual void Tick(float DeltaSeconds) override;

private:
	void Think();
	bool IsPlayerLooking(const FVector& Point, float MaxDistance, bool bNeedSight) const;
	APawn* SpawnCreature(bool bAsDefender);
	float TargetScale() const;

	UPROPERTY()
	TObjectPtr<UCreatureNestDefinition> Definition;

	TWeakObjectPtr<ACreatureNestSite> Site;
	FGuid NestId;
	ECreatureNestStage Stage = ECreatureNestStage::Seed;
	float Growth = 0.f;
	float Health01 = 1.f;
	bool bKnown = false;
	bool bDying = false;
	float CurrentScale = -1.f;
	double NextSpawnTime = 0.0;
	double NextDefenderTime = 0.0;
	TArray<TWeakObjectPtr<APawn>> Creatures;
	FTimerHandle ThinkTimer;
};
