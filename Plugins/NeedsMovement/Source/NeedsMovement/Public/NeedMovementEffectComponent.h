#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "NeedMovementEffectComponent.generated.h"

class UNeedComponent;

/** Speed modifier added while a need is in a stage. */
USTRUCT(BlueprintType)
struct NEEDSMOVEMENT_API FNeedSpeedEffect
{
	GENERATED_BODY()

	/** Stage (or parent of stages): Need.Hunger.Famished. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Needs")
	FGameplayTag StageTag;

	/** Modifier defined in the speed config data asset (DA_PlayerSpeed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Needs")
	FGameplayTag SpeedModifierTag;
};

/**
 * Links the owner's needs and its USpeedProfileComponent:
 * - a need stage adds a speed modifier (weak when famished...), removed when the stage ends;
 * - while sprinting, every need drains SprintDecayMultiplier times faster.
 */
UCLASS(ClassGroup = (Needs), meta = (BlueprintSpawnableComponent, DisplayName = "Need Movement Effects"))
class NEEDSMOVEMENT_API UNeedMovementEffectComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeedMovementEffectComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Needs")
	TArray<FNeedSpeedEffect> SpeedEffects;

	/** 1 = sprinting costs nothing more. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Needs", meta = (ClampMin = "0.0"))
	float SprintDecayMultiplier = 2.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UFUNCTION()
	void HandleStageChanged(FGameplayTag NewStage, FGameplayTag OldStage);

	void RefreshSpeedModifiers();

	/** Modifiers this component added, to remove only those. */
	TSet<FGameplayTag> AppliedModifiers;
	bool bSprintModifierApplied = false;
};
