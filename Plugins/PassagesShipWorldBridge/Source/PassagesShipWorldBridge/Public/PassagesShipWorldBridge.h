#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "PassagesShipWorldBridge.generated.h"

class APassageBase;
class UPassageSubsystem;

namespace PassagesShipWorldTags
{
	/** Put it in an incident's Affected Systems to make it seal the bulkheads of its zone. */
	PASSAGESSHIPWORLDBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Incident_AffectsSystem_Bulkhead);
}

/** Project Settings > Game > Passages Ship World Bridge. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Passages Ship World Bridge"))
class PASSAGESSHIPWORLDBRIDGE_API UPassagesShipWorldSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Incident types that seal the bulkheads of their zone (children included), e.g. Incident.Fire. */
	UPROPERTY(Config, EditAnywhere, Category = "Bulkheads", meta = (Categories = "Incident"))
	FGameplayTagContainer SealingIncidents;

	/** Any incident that reaches Critical also seals its zone. Off by default: bulkheads are rare events. */
	UPROPERTY(Config, EditAnywhere, Category = "Bulkheads")
	bool bSealOnCriticalIncidents = false;
};

/**
 * PROJECT GLUE between ShipWorld and Passages, re-evaluated on every incident change and when
 * passages appear (level streaming):
 * - every passage that needs power is powered unless an incident affecting Power reaches its
 *   Zone / Floor (elevators get stuck, motorised bulkheads stop);
 * - every active incident whose type is in SealingIncidents, or whose Affected Systems hold
 *   Incident.AffectsSystem.Bulkhead (or that is Critical, if enabled), orders the bulkheads of its
 *   zone and floor to seal, with the incident tag as the reason; resolving it reopens them.
 * Disable the plugin and passages ignore the ship (always powered, sealed only by scripts).
 */
UCLASS()
class PASSAGESSHIPWORLDBRIDGE_API UPassagesShipWorldBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Re-reads the incidents and applies power and seals. */
	UFUNCTION(BlueprintCallable, Category = "Passages|Ship")
	void Refresh();

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentsRestored();

	UFUNCTION()
	void HandlePassagesListChanged();

	bool DoesIncidentSeal(const FShipIncident& Incident) const;

	TWeakObjectPtr<UIncidentManager> BoundIncidentManager;
	TWeakObjectPtr<UPassageSubsystem> BoundPassages;
	/** Seal reasons given last time, to withdraw the ones that are over. */
	TSet<FGameplayTag> GivenReasons;
};
