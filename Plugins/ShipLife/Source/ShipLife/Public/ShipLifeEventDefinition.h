#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "ShipLifeEventDefinition.generated.h"

class UShipLifeAction;

UENUM(BlueprintType)
enum class EShipLifeVisibility : uint8
{
	Any,
	/** The marker is out of the player's view (behind, behind a wall): heard, not seen. */
	Hidden,
	/** The player looks at it (an elevator opening in front of you). */
	Visible
};

/**
 * One small thing the ship does on its own. Made of instanced actions, played at a marker
 * chosen by tags, distance and visibility, when the ship's state matches.
 *
 * Examples (see Docs/ShipLife.md): a gala announcement nobody attends, a phone ringing in an
 * empty cabin, an elevator arriving empty, a hull impact followed by a light cascade, a steam
 * leak, a music box starting in a child's cabin, a crewmate's last message on a screen.
 */
UCLASS(BlueprintType)
class SHIPLIFE_API UShipLifeEventDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Relative chance among the events that can play now. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selection", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	/** Ship state required (tension band, phase, incidents, tags set by other events). Empty = always. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selection")
	FGameplayTagQuery StateQuery;

	/** Minimum seconds between two plays of this event. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selection", meta = (ClampMin = "0.0"))
	float Cooldown = 300.f;

	/** Plays per run (saved). 0 = unlimited. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selection", meta = (ClampMin = "0"))
	int32 MaxOccurrences = 0;

	/** Not picked at random: only played by TriggerEvent / chained events / Blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selection")
	bool bManualOnly = false;

	/** Markers with any of these tags. Empty = no marker, plays near the listener. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placement")
	FGameplayTagContainer MarkerTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placement", meta = (ClampMin = "0.0"))
	float MinDistance = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placement", meta = (ClampMin = "0.0"))
	float MaxDistance = 3500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placement")
	EShipLifeVisibility Visibility = EShipLifeVisibility::Any;

	/** Pick the closest valid marker instead of a random one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placement")
	bool bPreferClosest = false;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Actions")
	TArray<TObjectPtr<UShipLifeAction>> Actions;

	/** Stable id (save): the asset name. */
	FName GetEventId() const { return GetFName(); }
};
