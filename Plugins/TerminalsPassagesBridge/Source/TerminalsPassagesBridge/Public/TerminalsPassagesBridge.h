#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TerminalCommandHandler.h"
#include "TerminalsPassagesBridge.generated.h"

class APassageBase;
class UPassageSubsystem;
class UTerminalSubsystem;

/**
 * Terminal commands on passages. [Link] = a linked actor or a Passage Id.
 *   Terminal.Command.Passages.Elevator.Call    sends the elevator to stop Value (0 = first stop) [Link, Value]
 *   Terminal.Command.Passages.Seal             orders the bulkheads of a zone shut (reason Passage.Seal.Manual) [Target, Floor]
 *   Terminal.Command.Passages.Unseal           lifts the manual order (fires and other reasons stay) [Target, Floor]
 *   Terminal.Command.Passages.Bulkhead.Open    forces one sealed bulkhead open (needs power) [Link]
 *   Terminal.Command.Passages.Open             opens a passage for good (grille, hatch, chute) [Link]
 */
namespace TerminalsPassagesTags
{
	TERMINALSPASSAGESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Passages);
	TERMINALSPASSAGESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Passages_Elevator_Call);
	TERMINALSPASSAGESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Passages_Seal);
	TERMINALSPASSAGESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Passages_Unseal);
	TERMINALSPASSAGESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Passages_Bulkhead_Open);
	TERMINALSPASSAGESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Passages_Open);
}

UCLASS()
class TERMINALSPASSAGESBRIDGE_API UTerminalPassagesHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalPassagesHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;

private:
	static APassageBase* FindPassage(const FTerminalCommandContext& Context);
};

/** PROJECT GLUE between Terminals and Passages: registers the handler above. */
UCLASS()
class TERMINALSPASSAGESBRIDGE_API UTerminalsPassagesBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	TWeakObjectPtr<UTerminalSubsystem> Terminals;

	UPROPERTY()
	TObjectPtr<UTerminalCommandHandler> Handler;
};
