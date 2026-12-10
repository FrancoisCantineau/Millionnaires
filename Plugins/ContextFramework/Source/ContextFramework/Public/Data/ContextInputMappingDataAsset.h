// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "ContextInputMappingDataAsset.generated.h"

class UInputMappingContext;
enum class ETriggerEvent : uint8;
class UInputAction;

USTRUCT()
struct CONTEXTFRAMEWORK_API FInputTagMapping
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TObjectPtr<const UInputAction> Action;

	UPROPERTY(EditAnywhere)
	FGameplayTag Tag;
	
	UPROPERTY(EditAnywhere)
	TArray<ETriggerEvent> Events;
};

/** Input mapping of a context: its mapping context, and the gameplay tag and trigger events each input action is forwarded with. */
UCLASS(Blueprintable)
class CONTEXTFRAMEWORK_API UContextInputMappingDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public :

	UPROPERTY(EditAnywhere)
	TObjectPtr<UInputMappingContext> MappingContext;
	
	UPROPERTY(EditAnywhere)
	TArray<FInputTagMapping> Mappings;

	/** Adds the entry of Action, or replaces its tag and events (for setup scripts: the struct is not exposed to Python). */
	UFUNCTION(BlueprintCallable, Category = "Context|Input")
	void SetTagMapping(const UInputAction* Action, FGameplayTag Tag, const TArray<ETriggerEvent>& Events);

#if WITH_EDITOR

	UFUNCTION(CallInEditor)
	void RefreshMappings();
	
	UFUNCTION(CallInEditor)
	void CleanUnusedMappings();
	
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

#endif
};
