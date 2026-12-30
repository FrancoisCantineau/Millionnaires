#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDOnboardingBridge.generated.h"

/**
 * The current hint of the tutorial at the top of the screen (nothing if the project gave the tutorial
 * its own hint widget), the key names for the device in the player's hands, and looking at the
 * gauges as a lesson: {HudKey} in the texts, Event.PlayerHUD.Checked as the proof.
 */
UCLASS()
class PLAYERHUDONBOARDINGBRIDGE_API UPlayerHUDOnboardingBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) override;
};
