#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDCrewTalentsBridge.generated.h"

/**
 * Notices about the crew member the player is: their job and their traits when the player becomes them, then
 * each weakness when the place wakes it up ("Claustrophobic: narrow places..."). Nothing stays on screen.
 */
UCLASS()
class PLAYERHUDCREWTALENTSBRIDGE_API UPlayerHUDCrewTalentsBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

protected:
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) override;

private:
	FName Shown;
	/** Weaknesses at work now. */
	TSet<FName> Awake;
	/** The same fear is not told again before this time (seconds of the world). */
	TMap<FName, double> QuietUntil;
};
