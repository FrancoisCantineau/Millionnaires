#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectTypes.h"
#include "GameplayTagContainer.h"
#include "DamageData.generated.h"

class UGameplayEffect;
class UAbilitySystemComponent;

USTRUCT(BlueprintType)
struct COMBATCORE_API FDamageData
{
	GENERATED_BODY()

public:
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> SourceActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UAbilitySystemComponent> SourceASC = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayEffectSpecHandle DamageSpec;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TSubclassOf<UGameplayEffect>> AdditionalEffects;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Radius = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector Origin = FVector::ZeroVector;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag ImpactCueTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag ExplosionCueTag;

	/** What the damage does (Damage.Kind.Blade, .Fire...). Read by UDamageStatic::OnModifyDamage listeners. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTagContainer DamageKinds;

	/** The object that dealt it (the weapon), when it is not SourceActor itself. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> Causer = nullptr;
};