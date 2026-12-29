#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ShortcutTypes.generated.h"

/** What a shortcut is, for texts and maps. */
UENUM(BlueprintType)
enum class EShortcutKind : uint8
{
	/** A door barred on one side. */
	Door,
	/** A folding ladder to bring down. */
	Ladder,
	/** A duct to clear. */
	Duct,
	/** A trapdoor. */
	Hatch,
	/** An elevator without current. */
	Elevator,
	Other
};

/** Where a shortcut stands, from the player's point of view. */
UENUM(BlueprintType)
enum class EShortcutState : uint8
{
	/** Never seen: nothing should give it away. */
	Unknown,
	/** Seen, still shut. */
	Spotted,
	/** Opened, but something is in the way for now (no current, sealed bulkhead). */
	Blocked,
	Open
};

/** The side a placed shortcut opens from. */
UENUM(BlueprintType)
enum class EShortcutSide : uint8
{
	Any,
	/** In front of the actor (red arrow). */
	Front,
	Back,
	/** From higher than the actor (a folding ladder). */
	Above,
	/** From lower than the actor (a trapdoor). */
	Below
};

/** One shortcut of the game: what the maps, the crew and the dashboards know about it. */
USTRUCT(BlueprintType)
struct SHIPSHORTCUTS_API FShortcutDef
{
	GENERATED_BODY()

	/** Unique id, the same as on the placed actor (Shortcut.Base.ServiceDoor). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut", meta = (Categories = "Shortcut"))
	FGameplayTag Tag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut")
	EShortcutKind Kind = EShortcutKind::Door;

	/** Zone it opens from. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut", meta = (Categories = "Zone"))
	FGameplayTag FromZone;

	/** Zone on the other side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut", meta = (Categories = "Zone"))
	FGameplayTag ToZone;

	/** Minutes to walk through it, once open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut", meta = (ClampMin = "0.0"))
	float Minutes = 1.f;

	/** Even open, only goes From -> To (a chute). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut")
	bool bOneWay = false;

	/** The crew sent out takes it too. Off for something only the player can do. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut")
	bool bCrewUsesIt = true;

	/** Links of the ship plan it stands for (l134...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut")
	TArray<FName> MapLinks;

	/** How to open it, shown once spotted ("Barred on the service corridor side"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut")
	FText Hint;

	/** Said on the radio when it opens. Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Radio", meta = (MultiLine = true))
	FText OpenedLine;

	/** Who says it: an id the radio bridge knows ("Mara"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Radio")
	FName Speaker;
};

/** An ordinary way between two zones, always there, both ways. */
USTRUCT(BlueprintType)
struct SHIPSHORTCUTS_API FShortcutWalk
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Walk", meta = (Categories = "Zone"))
	FGameplayTag ZoneA;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Walk", meta = (Categories = "Zone"))
	FGameplayTag ZoneB;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Walk", meta = (ClampMin = "0.0"))
	float Minutes = 1.f;
};

/** The way from one zone to another. */
USTRUCT(BlueprintType)
struct SHIPSHORTCUTS_API FShortcutTravel
{
	GENERATED_BODY()

	/** False when one of the zones is not in the network. */
	UPROPERTY(BlueprintReadOnly, Category = "Travel")
	bool bFound = false;

	/** Minutes with the shortcuts open now. */
	UPROPERTY(BlueprintReadOnly, Category = "Travel")
	float Minutes = 0.f;

	/** Minutes without any shortcut. */
	UPROPERTY(BlueprintReadOnly, Category = "Travel")
	float UsualMinutes = 0.f;

	/** Shortcuts taken, in order. */
	UPROPERTY(BlueprintReadOnly, Category = "Travel")
	TArray<FGameplayTag> Shortcuts;
};
