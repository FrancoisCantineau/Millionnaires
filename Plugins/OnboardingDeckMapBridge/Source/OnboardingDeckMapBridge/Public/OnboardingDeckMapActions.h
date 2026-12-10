#pragma once

#include "CoreMinimal.h"
#include "DeckMapTypes.h"
#include "OnboardingAction.h"
#include "OnboardingDeckMapActions.generated.h"

/** Draws the way on the ship map to a room or a zone (the route the map follows), or clears it. */
UCLASS(meta = (DisplayName = "Map Route"))
class ONBOARDINGDECKMAPBRIDGE_API UOnboardingAction_MapRoute : public UOnboardingAction
{
	GENERATED_BODY()

public:
	/** Ignored when bClear. */
	UPROPERTY(EditAnywhere, Category = "Map")
	FDeckMapRouteTarget Target;

	UPROPERTY(EditAnywhere, Category = "Map")
	bool bClear = false;

	virtual void Execute_Implementation(const FOnboardingContext& Context) const override;
};

/** Puts a pin on the ship map (or removes it, by Id). */
UCLASS(meta = (DisplayName = "Map Marker"))
class ONBOARDINGDECKMAPBRIDGE_API UOnboardingAction_MapMarker : public UOnboardingAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Map")
	FDeckMapMarker Marker;

	UPROPERTY(EditAnywhere, Category = "Map")
	bool bRemove = false;

	virtual void Execute_Implementation(const FOnboardingContext& Context) const override;
};
