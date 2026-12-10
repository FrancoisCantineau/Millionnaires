#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "ZoneResourceTypes.h"
#include "ZoneDefinition.generated.h"

class UTexture2D;

/**
 * Extra data other plugins hang on a zone, edited inline in the zone asset (same idea as item
 * fragments). The zone plugin never reads them: a loot bridge adds the items found in the zone's
 * lockers, the Dispatch bridge adds mission flavour, an AI plugin could add the creatures living
 * there. Read them with UZoneDefinition::FindFragmentByClass.
 */
UCLASS(Abstract, Blueprintable, BlueprintType, EditInlineNew, DefaultToInstanced, CollapseCategories)
class ZONERESOURCES_API UZoneFragment : public UObject
{
	GENERATED_BODY()
};

/**
 * One zone of the world: a room, a section, a deck, a dungeon floor. One asset per zone tag.
 * Zones are hierarchical through their tag (Zone.Quarter.Deck1 is inside Zone.Quarter): a zone
 * without its own asset borrows its parent's travel cost and danger.
 * Assets are found automatically (asset registry) or listed in Project Settings > Zone Resources.
 */
UCLASS(BlueprintType)
class ZONERESOURCES_API UZoneDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone", meta = (Categories = "Zone"))
	FGameplayTag ZoneTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	TObjectPtr<UTexture2D> Icon = nullptr;

	/** What kind of place this is (Zone.Trait.Luxury, Zone.Trait.Industrial, Zone.Trait.Dark...). Free tags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	FGameplayTagContainer ZoneTraits;

	/**
	 * How far the zone is from the hub (control room), in the game's own unit. The ship uses minutes
	 * of walking. Drives "go further when nearby stocks run out" and mission durations.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone", meta = (ClampMin = "0.0"))
	float TravelCost = 5.f;

	/** Base danger (creatures, hazards), 0..1. Live modifiers are added by the subsystem. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Danger01 = 0.2f;

	/** Known from the start (on the map). Others must be discovered (MarkZoneKnown). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	bool bKnownAtStart = true;

	/** Finite stocks found here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone|Resources", meta = (TitleProperty = "Resource"))
	TArray<FZoneResourceStock> Resources;

	/** Data added by other plugins (loot tables, mission flavour...). See UZoneFragment. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Zone|Fragments")
	TArray<TObjectPtr<UZoneFragment>> Fragments;

	/** First fragment of the given class, or null. */
	UFUNCTION(BlueprintPure, Category = "Zone", meta = (DeterminesOutputType = "FragmentClass"))
	const UZoneFragment* FindFragmentByClass(TSubclassOf<UZoneFragment> FragmentClass) const;

	template <typename T>
	const T* FindFragment() const
	{
		return Cast<T>(FindFragmentByClass(T::StaticClass()));
	}

	/** Display name, or the last part of the tag when empty. */
	UFUNCTION(BlueprintPure, Category = "Zone")
	FText GetDisplayNameOrTag() const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
