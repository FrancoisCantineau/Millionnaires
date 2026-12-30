#pragma once

#include "CoreMinimal.h"
#include "CreatureBehavior.h"
#include "CreatureBehavior_SearchHidingSpot.generated.h"

class UHidingSpotComponent;

/**
 * Goes to a hiding spot, stands in front of it and listens. It pulls the player out if it saw them get in,
 * or if it hears them meanwhile (breath, radio, moving). Otherwise it walks away and leaves this spot alone
 * for a while.
 * It suspects a spot because the player vanished near it, or because of a noise that came from it.
 * Score: CertainScore if it saw the player get in, else Score, low enough for a loud noise elsewhere to win.
 */
UCLASS(meta = (DisplayName = "Search Hiding Spot"))
class STEALTHCREATUREBRIDGE_API UCreatureBehavior_SearchHidingSpot : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_SearchHidingSpot();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Search")
	float Score = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Search")
	float CertainScore = 250.f;

	/** Longer than a held breath is long to hold, shorter than the longest one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Search", meta = (ClampMin = "0.1", Units = "s"))
	float ListenSeconds = 4.f;

	/** When it saw the player get in: the time to dread it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Search", meta = (ClampMin = "0.0", Units = "s"))
	float CertainSeconds = 1.2f;

	/** Leaves a spot found silent alone for this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Search", meta = (ClampMin = "0.0", Units = "s"))
	float IgnoreSeconds = 60.f;

	/** Gives up getting there after this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Search", meta = (ClampMin = "1.0", Units = "s"))
	float MaxWalkSeconds = 15.f;

	void Suspect(UHidingSpotComponent* Spot, bool bCertain);

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual FString GetDebugState() const override;

private:
	bool IsIgnored(const UHidingSpotComponent* Spot) const;
	void ListenForSuspects(const FCreatureKnowledge& Knowledge);
	/** Done with this spot, whatever came out of it. */
	void GiveUp();
	void Find();

	TWeakObjectPtr<UHidingSpotComponent> Suspected;
	bool bCertain = false;
	float SuspectedAt = -1000.f;
	bool bThere = false;
	float ThereSince = 0.f;
	TMap<TWeakObjectPtr<UHidingSpotComponent>, float> IgnoredUntil;
};
