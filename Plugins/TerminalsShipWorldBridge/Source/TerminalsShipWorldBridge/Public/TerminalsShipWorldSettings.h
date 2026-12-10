#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "TerminalsShipWorldSettings.generated.h"

/** Project Settings > Game > Terminals - Ship World. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Terminals - Ship World"))
class TERMINALSSHIPWORLDBRIDGE_API UTerminalsShipWorldSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Restore only gives back the power a terminal cut. A real failure (a power cut incident)
	 *  says "repair on site": the terminal shows the problem, it does not fix it. Reroute still
	 *  works (that is the price). Off = Restore ends any power cut of the zone. */
	UPROPERTY(Config, EditAnywhere, Category = "Power")
	bool bRestoreOnlyTerminalCuts = true;

	/** Incidents (and their children) that disturb the terminals of their zone. */
	UPROPERTY(Config, EditAnywhere, Category = "Interference")
	FGameplayTagContainer InterferenceIncidents;

	/** Signal quality of a disturbed terminal (1 = clean; below Project Settings > Terminals >
	 *  Signal Loss Threshold the connection drops now and then). */
	UPROPERTY(Config, EditAnywhere, Category = "Interference", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InterferenceSignal = 0.3f;
};
