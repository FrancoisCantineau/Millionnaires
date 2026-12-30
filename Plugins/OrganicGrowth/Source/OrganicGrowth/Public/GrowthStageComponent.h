#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "OrganicGrowthTypes.h"
#include "Engine/EngineTypes.h"
#include "GrowthStageComponent.generated.h"

class UPrimitiveComponent;
class UMaterialInstanceDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGrowthAmountChanged, float, Growth01);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnGrowthObjectDamaged, float, Damage, FGameplayTag, Kind, AActor*, DamageInstigator);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGrowthObjectCleared, FGameplayTag, Kind, AActor*, ClearInstigator);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGrowthObjectRegrown);

/**
 * Makes an actor part of the growth: it reads the growth of its area and shows it.
 *
 * - Growth01 goes from 0 when the area reaches AppearStage to 1 when it reaches FullStage
 *   (smoothly, over GrowSeconds, never jumping).
 * - Every primitive component of the owner with the component tag GrowthComponentTag ("Growth")
 *   follows it: hidden at 0, scaled from a seedling to its placed size (bScaleGrowth; primitives
 *   hidden in game as placed, such as blocker boxes, keep their size and stay hidden), material
 *   scalar parameter MaterialParameter ("Growth") set on it, collision on from CollisionFrom
 *   (once nobody stands in it).
 *   Build the look in Blueprint: veins, a membrane across a door, roots over a console.
 * - Damageable (bDamageable): cut, burnt, hit (ApplyGrowthDamage, multipliers per kind). At 0 health
 *   it is cleared: hidden, no collision, gone for a while (cut: CutRegrowHours, burnt:
 *   BurnRegrowHours, Project Settings), then it grows back if its area still has the stage.
 *   Burning also removes a little growth from the area. Cleared state is saved by id.
 * - Area: AreaTag, or else the first actor tag of the owner that is a gameplay tag under Zone.
 */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class ORGANICGROWTH_API UGrowthStageComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGrowthStageComponent();

	/** The area this growth belongs to. Empty = the owner's actor tag starting with "Zone.". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth")
	FGameplayTag AreaTag;

	/** Stage at which it starts to show. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth")
	EGrowthStage AppearStage = EGrowthStage::Creeping;

	/** Stage at which it is fully grown. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth")
	EGrowthStage FullStage = EGrowthStage::Overgrown;

	/** Lowest Growth01 shown while the area has any growth at all (a heart is never invisible). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinGrowth = 0.f;

	/** Real seconds to follow a change of the area (growth creeps in, it never pops). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth", meta = (ClampMin = "0.0"))
	float GrowSeconds = 6.f;

	/** Component tag of the owner's primitives that show the growth. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth|Look")
	FName GrowthComponentTag = TEXT("Growth");

	/** Scales tagged primitives from a seedling to their placed size. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth|Look")
	bool bScaleGrowth = true;

	/** Scale of a seedling, relative to the placed size. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth|Look", meta = (ClampMin = "0.01", ClampMax = "1.0", EditCondition = "bScaleGrowth"))
	float SeedlingScale = 0.15f;

	/** Scalar parameter set to Growth01 on the tagged primitives' materials (None = none). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth|Look")
	FName MaterialParameter = TEXT("Growth");

	/** Tagged primitives collide (block the way) from this Growth01. Above 1 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth|Look", meta = (ClampMin = "0.0"))
	float CollisionFrom = 0.6f;

	/** Can be cut, burnt or hit away. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth|Damage")
	bool bDamageable = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth|Damage", meta = (ClampMin = "1.0", EditCondition = "bDamageable"))
	float MaxHealth = 120.f;

	/** Damage multiplier per kind (Growth.Damage.Cut, .Burn, .Blunt, .Pierce). A kind not listed = 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth|Damage", meta = (EditCondition = "bDamageable"))
	TMap<FGameplayTag, float> DamageMultipliers;

	/** Grows back after being cleared (an obstruction does; a heart does not). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth|Damage", meta = (EditCondition = "bDamageable"))
	bool bCanRegrow = true;

	/** Saved id. Empty = the owner's path in its level (stable as long as the actor is not renamed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth|Save")
	FName GrowthId;

	// ---- Use ---------------------------------------------------------------------------------

	/** Hurts the growth. Returns the damage really taken (0 if not damageable, not grown or cleared). */
	UFUNCTION(BlueprintCallable, Category = "Growth", meta = (Categories = "Growth.Damage"))
	float ApplyGrowthDamage(float Damage, FGameplayTag Kind, AActor* DamageInstigator = nullptr);

	/** Clears it at once (script, cutscene). */
	UFUNCTION(BlueprintCallable, Category = "Growth")
	void Clear(FGameplayTag Kind, AActor* ClearInstigator = nullptr);

	/** Hides it as cleared without events or records (state restored from a save). */
	void SetClearedSilently();

	UFUNCTION(BlueprintPure, Category = "Growth")
	float GetGrowth01() const { return bCleared ? 0.f : DisplayedGrowth; }

	/** Where it is going (the area's growth), before smoothing. */
	UFUNCTION(BlueprintPure, Category = "Growth")
	float GetTargetGrowth01() const { return TargetGrowth; }

	UFUNCTION(BlueprintPure, Category = "Growth")
	bool IsCleared() const { return bCleared; }

	/** Present and in the way (grown, not cleared). */
	UFUNCTION(BlueprintPure, Category = "Growth")
	bool IsGrown() const { return !bCleared && DisplayedGrowth > 0.f; }

	UFUNCTION(BlueprintPure, Category = "Growth")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Growth")
	FGameplayTag GetArea() const;

	UFUNCTION(BlueprintPure, Category = "Growth")
	FName GetGrowthId() const;

	/** Re-reads the area (called by itself whenever the growth changes). */
	UFUNCTION(BlueprintCallable, Category = "Growth")
	void Refresh(bool bSnap = false);

	/** Growth01 changed (every frame while it moves). */
	UPROPERTY(BlueprintAssignable, Category = "Growth")
	FOnGrowthAmountChanged OnGrowthAmountChanged;

	/** It reached Growth01 = 1. */
	UPROPERTY(BlueprintAssignable, Category = "Growth")
	FOnGrowthAmountChanged OnFullyGrown;

	UPROPERTY(BlueprintAssignable, Category = "Growth")
	FOnGrowthObjectDamaged OnDamaged;

	UPROPERTY(BlueprintAssignable, Category = "Growth")
	FOnGrowthObjectCleared OnCleared;

	UPROPERTY(BlueprintAssignable, Category = "Growth")
	FOnGrowthObjectRegrown OnRegrown;

	/** A save was loaded (or a new game started) in this level and the component shows it. For its actor. */
	FSimpleMulticastDelegate OnStateRestoredNative;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UFUNCTION()
	void HandleGrowthChanged();

	/** A save loaded without leaving the level: what was cleared or grown since is forgotten. */
	UFUNCTION()
	void HandleGrowthRestored();

	/** Cleared or not, as recorded, at full health and already in place. */
	void ReadRecordedState();

	/** Cleared growth checks every step whether its time is over (levels may not move). */
	UFUNCTION()
	void HandleGrowthStepped(float GameHours);

	float ComputeTargetGrowth() const;
	void ApplyVisuals(float Growth01);
	void CollectGrowthPrimitives();
	/** A pawn stands where Primitive is about to become solid. */
	bool IsPawnInside(const UPrimitiveComponent& Primitive) const;
	void PublishObjectEvent(const FGameplayTag& EventTag, const FGameplayTag& Kind, AActor* EventInstigator) const;

	struct FTrackedPrimitive
	{
		TWeakObjectPtr<UPrimitiveComponent> Primitive;
		FVector PlacedScale = FVector::OneVector;
		TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Materials;
		TEnumAsByte<ECollisionEnabled::Type> PlacedCollision = ECollisionEnabled::QueryAndPhysics;
		/** Hidden in game as placed (a blocker box): stays hidden and keeps its size. */
		bool bPlacedHidden = false;
	};
	TArray<FTrackedPrimitive> Tracked;

	float DisplayedGrowth = 0.f;
	float TargetGrowth = 0.f;
	float Health = 0.f;
	bool bCleared = false;
	bool bWasFull = false;
	/** Some primitive should collide but somebody stands in it: tried again every frame. */
	bool bCollisionWaiting = false;
	mutable FGameplayTag CachedArea;
};
