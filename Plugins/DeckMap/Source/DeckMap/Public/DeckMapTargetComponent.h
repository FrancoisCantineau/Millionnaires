#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DeckMapTypes.h"
#include "DeckMapTargetComponent.generated.h"

/**
 * Shows its actor on the maps (a quest item, a crew member to find, a door to repair...).
 * Optionally the route leads to it. Add it in Blueprint; toggle with SetMapVisible.
 */
UCLASS(ClassGroup = (DeckMap), meta = (BlueprintSpawnableComponent))
class DECKMAP_API UDeckMapTargetComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDeckMapTargetComponent();

	/** Kind, label, glyph, colour... Anchor and Source are filled from the actor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deck Map")
	FDeckMapMarker Marker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deck Map")
	bool bVisibleOnMap = true;

	/** The route leads here (highest RoutePriority wins over other targets). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deck Map")
	bool bIsRouteTarget = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deck Map", meta = (EditCondition = "bIsRouteTarget"))
	int32 RoutePriority = 10;

	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void SetMapVisible(bool bVisible) { bVisibleOnMap = bVisible; }

	/** The marker as drawn now (anchored on the actor's location). */
	FDeckMapMarker MakeMarker() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
