#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "CrewRescueSite.generated.h"

class APawn;
class UArrowComponent;
class UBillboardComponent;
class UItemDefinition;

/**
 * A place where a lost crewmate can be this run: placed by hand in a closed room (pantry, cold
 * room, cabin, maintenance closet). The director decides which sites are used.
 *
 * - The crewmate spawns at this actor's transform (arrow = facing).
 * - RoomDoor: the lockable actor keeping it in (a door with an AccessLockComponent whose key id
 *   matches KeyItem). Locked while a crewmate waits, optionally unlocked when the site is unused.
 * - KeyItem is hidden in one of KeyContainers (loot containers, a body, a desk...), chosen once
 *   per run and remembered. Empty KeyItem = no key (the room opens another way: code, crowbar).
 */
UCLASS(Blueprintable, meta = (DisplayName = "Crew Rescue Site"))
class CREWRESCUE_API ACrewRescueSite : public AActor
{
	GENERATED_BODY()

public:
	ACrewRescueSite();

	/** Stable id. Empty = derived from the actor's path. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rescue")
	FName SiteId;

	/** What this site is (zone, room kind): roster entries can require tags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rescue")
	FGameplayTagContainer SiteTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rescue")
	TSoftObjectPtr<AActor> RoomDoor;

	/** Lock RoomDoor while a crewmate waits here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rescue")
	bool bLockRoomWhenOccupied = true;

	/** Unlock RoomDoor when nobody is placed here this run (otherwise it keeps its level state). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rescue")
	bool bUnlockRoomWhenUnused = false;

	/** The key that opens RoomDoor (an item with a key fragment). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rescue|Key")
	TObjectPtr<UItemDefinition> KeyItem;

	/** Containers where the key may be hidden (one is picked per run). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rescue|Key")
	TArray<TSoftObjectPtr<AActor>> KeyContainers;

	/** Also consider containers carrying this actor tag within KeySearchRadius (0 = off). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rescue|Key")
	FName KeyContainerActorTag = TEXT("Crew.KeyHolder");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rescue|Key", meta = (ClampMin = "0.0"))
	float KeySearchRadius = 0.f;

	UFUNCTION(BlueprintPure, Category = "Rescue")
	FName GetSiteId() const;

	/** Every container the key may go to (explicit list + tagged ones in range). */
	TArray<AActor*> GatherKeyContainers() const;

	/** The crewmate placed here this run (if spawned). */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Rescue")
	TObjectPtr<APawn> Occupant;

protected:
#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UBillboardComponent> Sprite;

	UPROPERTY()
	TObjectPtr<UArrowComponent> Arrow;
#endif
};
