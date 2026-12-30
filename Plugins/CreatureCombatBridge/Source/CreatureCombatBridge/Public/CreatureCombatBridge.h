#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "CreatureCombatBridge.generated.h"

class UAbilitySystemComponent;
class UCreatureBrainComponent;
struct FDamageData;

/** How one kind of creature takes hits. */
USTRUCT(BlueprintType)
struct CREATURECOMBATBRIDGE_API FCreatureCombatRule
{
	GENERATED_BODY()

	/** Kinds of damage it takes otherwise than x1 (Damage.Kind.* -> multiplier: 0.3 = armour, 2 = weakness). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	TMap<FGameplayTag, float> DamageKinds;

	/** Used instead of Damage Kinds while it is frozen by light. Empty = same as usual. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	TMap<FGameplayTag, float> FrozenDamageKinds;

	/** Damage in a short time that makes it stagger (cuts an attack short). 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reaction", meta = (ClampMin = "0.0"))
	float StaggerDamage = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reaction", meta = (ClampMin = "0.0"))
	float StaggerTime = 0.8f;

	/** Seconds before it can stagger again: weapons never pin it down. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reaction", meta = (ClampMin = "0.0"))
	float StaggerCooldown = 4.f;

	/** Under this share of its health it runs away and hides, once. It comes back angry. 0 = fights to the end. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reaction", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FleeHealth01 = 0.35f;

	/** Seconds it stays away. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reaction", meta = (ClampMin = "0.0"))
	float FleeTime = 25.f;
};

/** Project Settings > Game > Creatures and Weapons. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Creatures and Weapons"))
class CREATURECOMBATBRIDGE_API UCreatureCombatSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The five starting archetypes. */
	UCreatureCombatSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Creature.Archetype.* -> how it takes hits. An archetype that is not listed is left alone. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Creatures", meta = (Categories = "Creature.Archetype"))
	TMap<FGameplayTag, FCreatureCombatRule> Rules;

	/** Damage older than this (seconds) no longer counts towards a stagger. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Creatures", meta = (ClampMin = "0.1"))
	float StaggerWindow = 1.5f;
};

/**
 * Creatures react to weapons: resistances and weaknesses, stagger, flight, they turn to whoever hit them,
 * and their brain stops when they die (Event.Threat.Killed on the event bus). Nothing to place.
 */
UCLASS()
class CREATURECOMBATBRIDGE_API UCreatureCombatBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	struct FTracked
	{
		float RecentDamage = 0.f;
		float LastHitTime = -1000.f;
		float NextStaggerTime = 0.f;
		bool bFled = false;
		TWeakObjectPtr<UAbilitySystemComponent> AbilitySystem;
		FDelegateHandle DeathHandle;
	};

	UCreatureBrainComponent* FindBrain(AActor* Target) const;
	const FCreatureCombatRule* FindRule(const UCreatureBrainComponent& Brain) const;
	FTracked& Track(AActor* Target);

	void HandleModifyDamage(const FDamageData& DamageData, AActor* Target, float& Multiplier);
	void HandleDamaged(const FDamageData& DamageData, AActor* Target, float Amount, const FVector& Point);
	void HandleDeadTag(const FGameplayTag Tag, int32 Count, TWeakObjectPtr<AActor> Target);

	FDelegateHandle ModifyHandle;
	FDelegateHandle DamagedHandle;
	TMap<TWeakObjectPtr<AActor>, FTracked> Tracked;
};
