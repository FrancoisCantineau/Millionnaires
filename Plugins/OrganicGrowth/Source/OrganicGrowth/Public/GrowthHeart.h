#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "GrowthHeart.generated.h"

class UStaticMeshComponent;
class UGrowthStageComponent;

/**
 * The source of the growth of an area: while it lives, its area grows (and, once overgrown, feeds
 * its neighbours). Hard to cut, burns well. Killing it takes HeartDeathLevelDrop from its area
 * and leaves the area withering, unless it is already overgrown enough to keep going on its own
 * or a neighbour keeps feeding it: then it must be burnt back too.
 *
 * Its death is saved. List it in Project Settings > Organic Growth > Starting Hearts (same Heart
 * Id) so its area grows from the first minute, even before its level is loaded.
 */
UCLASS(Blueprintable)
class ORGANICGROWTH_API AGrowthHeart : public AActor
{
	GENERATED_BODY()

public:
	AGrowthHeart();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Growth")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Growth")
	TObjectPtr<UStaticMeshComponent> HeartMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Growth")
	TObjectPtr<UGrowthStageComponent> Growth;

	/** Saved id, the same as in Starting Hearts. Empty = the actor's name in its level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth")
	FName HeartId;

	UFUNCTION(BlueprintPure, Category = "Growth")
	FName GetHeartId() const;

	UFUNCTION(BlueprintPure, Category = "Growth")
	bool IsAlive() const;

	/** Died (now or in a save). Play the death in Blueprint (collapse, smoke, scream). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Growth", meta = (DisplayName = "On Heart Died"))
	void BP_OnHeartDied(bool bFromSave);

	/** It was dead and a loaded save has it alive: undo what On Heart Died did. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Growth", meta = (DisplayName = "On Heart Back"))
	void BP_OnHeartBack();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleCleared(FGameplayTag Kind, AActor* ClearInstigator);

	/** A save was loaded without leaving the level. */
	void HandleStateRestored();

	/** Tells the subsystem about this heart and shows it dead or alive as recorded. */
	void ShowRecordedLife();

	/** The death was shown (On Heart Died). */
	bool bShownDead = false;
};
