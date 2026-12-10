#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "SabotageTypes.h"
#include "SabotageSite.generated.h"

class ASabotageClue;
class USceneComponent;

/**
 * A place the culprit can strike: a breaker box, a valve, a door control, a server rack. Placed by
 * hand. While an act is prepared here, a player who comes within InterruptRadius (with a line of
 * sight) catches the culprit in the act. After the act, the clue is spawned at ClueSpot.
 *
 * Blueprint hooks (sparks, footsteps, a shadow running away): OnPreparing, OnCommitted, OnCaught.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Sabotage Site"))
class SABOTAGE_API ASabotageSite : public AActor
{
	GENERATED_BODY()

public:
	ASabotageSite();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sabotage")
	TObjectPtr<USceneComponent> Root;

	/** Where clues appear (move it onto the floor or the console). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sabotage")
	TObjectPtr<USceneComponent> ClueSpot;

	/** Stable id. Empty = the actor's name in the level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sabotage")
	FName SiteId;

	/** Zone of the site (Zone.Quarter.Deck2...): the act hits this zone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sabotage")
	FGameplayTag Zone;

	/** Acts possible here (Sabotage.Act.*). Empty = every act. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sabotage", meta = (Categories = "Sabotage.Act"))
	FGameplayTagContainer AcceptedActs;

	/** Chance to be chosen, relative to the other matching sites. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sabotage", meta = (ClampMin = "0"))
	float Weight = 1.f;

	/** Distance at which the player catches the culprit during the preparation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sabotage", meta = (ClampMin = "0"))
	float InterruptRadius = 700.f;

	/** The player must see the site (no wall between). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sabotage")
	bool bInterruptNeedsLineOfSight = true;

	UFUNCTION(BlueprintPure, Category = "Sabotage")
	FName GetSiteId() const;

	bool AcceptsAct(const FGameplayTag& ActTag) const;

	/** Called by the subsystem. */
	void NotifyPreparing(const FSabotageAct& Act);
	void NotifyActEnded(const FSabotageAct& Act);

	/** Spawns the missing clue actors and removes the examined ones. */
	void SyncClues();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Sabotage")
	void OnPreparing(const FSabotageAct& Act);

	UFUNCTION(BlueprintImplementableEvent, Category = "Sabotage")
	void OnCommitted(const FSabotageAct& Act);

	/** The player caught the culprit here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Sabotage")
	void OnCaught(const FSabotageAct& Act);

private:
	FTimerHandle WatchTimer;

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<ASabotageClue>> SpawnedClues;

	void WatchForPlayer();
	void Register();
};
