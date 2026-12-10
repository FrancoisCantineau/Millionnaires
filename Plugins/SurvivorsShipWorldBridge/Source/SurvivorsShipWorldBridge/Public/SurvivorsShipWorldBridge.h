#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Map/Events/IncidentManager.h"
#include "Subsystems/WorldSubsystem.h"
#include "SurvivorTypes.h"
#include "SurvivorsShipWorldBridge.generated.h"

/** Deal condition: the power must be on in a zone ("Bring the lights back, I'll make it worth it"). */
UCLASS(meta = (DisplayName = "Power on in a zone"))
class SURVIVORSSHIPWORLDBRIDGE_API USurvivorCondition_ZonePowered : public USurvivorDealCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	FGameplayTag Zone;

	/** -1 = every deck. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	int32 Floor = -1;

	virtual bool IsMet_Implementation(USurvivorComponent* Survivor, AActor* Player) const override;
};

/**
 * PROJECT GLUE between Survivors and ShipWorld: survivors' intercoms (ASurvivorIntercom with a
 * Zone) lose power during a power cut of their zone. Knocking on a door still works.
 * Disable it and intercoms always work.
 */
UCLASS()
class SURVIVORSSHIPWORLDBRIDGE_API USurvivorsShipWorldBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentsRestored();

	void Refresh();

	TWeakObjectPtr<UIncidentManager> BoundIncidentManager;
};
