#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "CreatureNestSite.generated.h"

class ACreatureNestActor;
class UCreatureNestDefinition;
struct FCreatureNestState;

/**
 * A place where a nest can sit: placed BY HAND in a level (a dark corner of a duct, behind the
 * cold room shelves, under a ceiling). When a nest of its zone has no site yet, it takes this one;
 * the site then spawns the nest actor and keeps it in step with the simulation.
 * A site can also lay its own nest once per game (StartingNest).
 */
UCLASS(Blueprintable, meta = (DisplayName = "Creature Nest Site"))
class CREATURENESTS_API ACreatureNestSite : public AActor
{
	GENERATED_BODY()

public:
	ACreatureNestSite();

	/** Stable id saved with the nest. None = level name + actor name (fine for placed actors). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nest Site")
	FName SiteId;

	/** Zone of the site (Zone.*). Empty = asked to a bridge from the location (zone volumes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nest Site")
	FGameplayTag ZoneTag;

	/** Only these nest kinds (Nest.Kind.*) may sit here. Empty = any. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nest Site", meta = (Categories = "Nest.Kind"))
	FGameplayTagContainer AcceptedKinds;

	/** Lays this nest here once per game, the first time the level is loaded. Empty = waits for a spread. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nest Site|Start")
	TSoftObjectPtr<UCreatureNestDefinition> StartingNest;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nest Site|Start", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StartingGrowth = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nest Site|Start")
	bool bStartingKnown = false;

	/** Where creatures come out, relative to the site. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nest Site", meta = (MakeEditWidget = true))
	FVector CreatureSpawnOffset = FVector(0.f, 0.f, 100.f);

	UFUNCTION(BlueprintPure, Category = "Nest Site")
	FName GetSiteId() const;

	/** ZoneTag, or the zone a bridge found at the site's location. */
	UFUNCTION(BlueprintPure, Category = "Nest Site")
	FGameplayTag GetZone() const;

	UFUNCTION(BlueprintPure, Category = "Nest Site")
	bool AcceptsDefinition(const UCreatureNestDefinition* Definition) const;

	/** The nest sitting here (invalid if free). */
	UFUNCTION(BlueprintPure, Category = "Nest Site")
	FGuid GetHostedNest() const { return HostedNest; }

	UFUNCTION(BlueprintPure, Category = "Nest Site")
	ACreatureNestActor* GetNestActor() const { return NestActor.Get(); }

	UFUNCTION(BlueprintPure, Category = "Nest Site")
	FVector GetCreatureSpawnLocation() const;

	/** Called by the subsystem: the nest sitting here now (spawns or updates its actor). */
	void ShowNest(const FCreatureNestState& Nest);

	/** Called by the subsystem: the site is free again (bKilled: the actor plays its death). */
	void ClearNest(bool bKilled, FGameplayTag DamageKind);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	FGuid HostedNest;
	TWeakObjectPtr<ACreatureNestActor> NestActor;
	mutable FName CachedId;
	mutable FGameplayTag ResolvedZone;
	mutable bool bZoneResolved = false;
};
