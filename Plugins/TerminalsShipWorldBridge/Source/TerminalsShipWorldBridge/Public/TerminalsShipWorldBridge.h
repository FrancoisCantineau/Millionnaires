#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TerminalCommandHandler.h"
#include "Map/Events/IncidentManager.h"
#include "TerminalsShipWorldBridge.generated.h"

class ATerminalActor;
class UTerminalSubsystem;

/** Terminal.Command.Ship.Power.*: cut, restore, toggle, reroute the power of a zone. */
UCLASS()
class TERMINALSSHIPWORLDBRIDGE_API UTerminalShipPowerHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalShipPowerHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;

private:
	FTerminalCommandResult Cut(UIncidentManager& Incidents, UTerminalSubsystem* Terminals, const FGameplayTag& Zone, int32 Floor) const;
	FTerminalCommandResult Restore(UIncidentManager& Incidents, UTerminalSubsystem* Terminals, const FGameplayTag& Zone, int32 Floor) const;
	FTerminalCommandResult Reroute(UIncidentManager& Incidents, UTerminalSubsystem* Terminals, const FGameplayTag& Zone, const FGameplayTag& Payer, int32 Floor) const;
};

/** Terminal.Command.Ship.Door.Open / Close: the linked AShipDoor. */
UCLASS()
class TERMINALSSHIPWORLDBRIDGE_API UTerminalShipDoorHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalShipDoorHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;
};

/** Terminal.Command.Ship.Incidents: the dashboard as text. */
UCLASS()
class TERMINALSSHIPWORLDBRIDGE_API UTerminalShipIncidentsHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalShipIncidentsHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;
};

/**
 * PROJECT GLUE between Terminals and ShipWorld.
 *  - Registers the ship commands above in UTerminalSubsystem.
 *  - Terminals go dark while a power cut reaches their Zone / Floor (Incident.AffectsSystem.Power),
 *    and boot again when it ends.
 *  - Incidents listed in Project Settings > Terminals - Ship World > Interference Incidents
 *    disturb the terminals of their zone (static, dropped connections).
 * Disable this plugin: terminals keep working on their own, without ship commands.
 */
UCLASS()
class TERMINALSSHIPWORLDBRIDGE_API UTerminalsShipWorldBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Re-reads every incident for every terminal of this world. */
	void Refresh();

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentsRestored();

	void HandleTerminalRegistered(ATerminalActor* Terminal);
	void RefreshTerminal(ATerminalActor* Terminal) const;

	TWeakObjectPtr<UIncidentManager> BoundIncidentManager;
	TWeakObjectPtr<UTerminalSubsystem> BoundTerminals;
	FDelegateHandle RegisteredHandle;

	UPROPERTY()
	TArray<TObjectPtr<UTerminalCommandHandler>> Handlers;
};
