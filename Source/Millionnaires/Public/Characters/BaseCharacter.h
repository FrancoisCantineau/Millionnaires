/*
 * Millionaire Project, 2025
 * Created by:  "0nnen"
 * Class: "BaseCharacter" - Header
 * Notes: Common base of every character (player and enemies): GAS, character definition, death.
 */

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"

//* GAS */
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Data/CharacterDefinition.h"
#include "GameplayAbilitySystem/AbilityListOwner.h"
#include "GameplayAbilitySystem/Attributes/BaseAttributeSet.h"
#include "GameplayAbilitySystem/Attributes/StatusAttributeSet.h"

#include "BaseCharacter.generated.h"

class UCharacterStatsComponent;
class UDeathHandlerComponent;
class UMotionWarpingComponent;
class UContextualAnimSceneActorComponent;

/**
 * Common base of every character, player and enemies.
 *  - Ability system component with the base (health) and status attribute sets.
 *  - Character definition (DataCharacter): init effect, max health and abilities, applied once
 *    (BeginPlay or PossessedBy, whichever comes first).
 *  - Death: when State.Dead is added, runs the DeathHandlerComponent added in Blueprint.
 *  - Motion warping and contextual animation components for traversal and synced animations.
 */
UCLASS(Abstract)
class MILLIONNAIRES_API ABaseCharacter : public ACharacter, public IAbilitySystemInterface, public IAbilityListOwner
{
	GENERATED_BODY()

public:
	ABaseCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Names of the optional animation components, for ObjectInitializer.DoNotCreateDefaultSubobject. */
	static const FName MotionWarpingComponentName;
	static const FName ContextualAnimComponentName;

	//~ IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	//~ IAbilityListOwner
	virtual const TArray<FAbilityInfosStruct>& GetSortedAbilities() const override { return AbilitiesSorted; }

	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;

	/** Definition of this character: name, stats, meshes, init effect and abilities. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TObjectPtr<UCharacterDefinition> DataCharacter;

	/** Abilities granted from the definition, sorted by priority. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TArray<FAbilityInfosStruct> AbilitiesSorted;

	/** Current target (set by gameplay or AI). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	TObjectPtr<AActor> Target;

protected:
	virtual void BeginPlay() override;

	/** Applies the definition's init effect and grants its abilities, once. */
	void InitializeGAS();

	void InitAttributes();

	/** Initialize the abilities */
	UFUNCTION(BlueprintCallable, Category = "GAS")
	void GiveAbilities();

	/** Called when State.Dead changes: runs the death handler. */
	virtual void OnDeadTagChanged(const FGameplayTag CallbackTag, int32 NewCount);

	//* GAS */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AbilitySystem")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UBaseAttributeSet> BaseAttributesSet;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UStatusAttributeSet> StatusAttributesSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|Components", meta = (AllowPrivateAccess = "true", ToolTip = "Component that manages health, hunger and basic character data."))
	TObjectPtr<UCharacterStatsComponent> StatsComponent;

	/** Found on first death (added in Blueprint). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|Components")
	TObjectPtr<UDeathHandlerComponent> DeathHandler;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AbilitySystem")
	EGameplayEffectReplicationMode AscReplicationMode = EGameplayEffectReplicationMode::Mixed;

	UPROPERTY()
	bool bAttributesInitialized = false;

	/** Copy of the definition's init effect (read-only, for debugging). */
	UPROPERTY(VisibleAnywhere, Category = "GAS")
	TSubclassOf<UGameplayEffect> InitialStatsEffect;

	//* ANIMATION (optional, may be null) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UMotionWarpingComponent> MotionWarpingComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UContextualAnimSceneActorComponent> ContextualAnimSceneActorComponent;

private:
	FDelegateHandle DeadTagHandle;
};
