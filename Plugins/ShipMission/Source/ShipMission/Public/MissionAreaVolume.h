#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "MissionAreaVolume.generated.h"

class UBoxComponent;
class UPrimitiveComponent;

/**
 * A box that tells the mission when the player enters or leaves an area.
 * - Area.ControlRoom around the control room: the timer starts when the player leaves it,
 *   the mission succeeds when he comes back with the objectives done.
 * - Any other tag (Area.Technical.Corridor...) for "OnEnterArea" cues: a crew member
 *   speaks when the player reaches a place.
 * Several volumes can share a tag (an L-shaped room = two boxes).
 * Follows the player from one body to the next (a crewmate takes over): the new pawn may already
 * stand inside, the old one no longer counts.
 */
UCLASS(Blueprintable)
class SHIPMISSION_API AMissionAreaVolume : public AActor
{
	GENERATED_BODY()

public:
	AMissionAreaVolume();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	FGameplayTag AreaTag;

	UFUNCTION(BlueprintPure, Category = "Mission")
	bool IsPlayerInside() const { return bPlayerInside; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission")
	TObjectPtr<UBoxComponent> Box;

private:
	UFUNCTION()
	void OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnBoxEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	/** Asks the box who is in it now, instead of waiting for an overlap event. */
	void RefreshPlayerInside();

	static bool IsLocalPlayerPawn(const AActor* Actor);
	void SetPlayerInside(bool bInside);

	bool bPlayerInside = false;
	TWeakObjectPtr<class APlayerController> BoundController;
	FTimerHandle BindTimer;
	void BindController();
};
