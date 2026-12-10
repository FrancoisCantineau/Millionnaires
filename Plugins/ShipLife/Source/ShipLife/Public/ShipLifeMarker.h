#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "ShipLifeMarker.generated.h"

class UBillboardComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShipLifeCue, AShipLifeMarker*, Marker, FName, Cue);

/**
 * A spot where the ship can come alive, placed by hand: alone (a sound source) or as a child
 * Blueprint holding a phone, an elevator call panel, a vent grille. Events pick markers by tag.
 * A Blueprint subclass reacts to cues (OnCue) to animate what is there.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Ship Life Marker"))
class SHIPLIFE_API AShipLifeMarker : public AActor
{
	GENERATED_BODY()

public:
	AShipLifeMarker();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship Life")
	FGameplayTagContainer MarkerTags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship Life")
	bool bEnabled = true;

	/** Seconds before this marker can be used again by any event. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship Life", meta = (ClampMin = "0.0"))
	float Cooldown = 90.f;

	UFUNCTION(BlueprintCallable, Category = "Ship Life")
	void PlayCue(FName Cue);

	UFUNCTION(BlueprintPure, Category = "Ship Life")
	bool IsAvailable() const;

	void MarkUsed();

	UPROPERTY(BlueprintAssignable, Category = "Ship Life")
	FOnShipLifeCue OnCuePlayed;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Animate what is here (doors, handset, screen). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Ship Life")
	void OnCue(FName Cue);

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UBillboardComponent> Sprite;
#endif

private:
	double LastUsedTime = -1.0e9;
};
