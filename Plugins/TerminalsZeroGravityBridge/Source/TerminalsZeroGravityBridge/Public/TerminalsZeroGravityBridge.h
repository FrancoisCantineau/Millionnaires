#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"
#include "Subsystems/WorldSubsystem.h"
#include "TerminalCommandHandler.h"
#include "ZeroGravityTypes.h"
#include "TerminalsZeroGravityBridge.generated.h"

class UTerminalSubsystem;

/**
 * Terminal commands on the gravity of an area [Target = area tag, empty = whole level]:
 *   Terminal.Command.Gravity.Off        no gravity
 *   Terminal.Command.Gravity.Unstable   cuts out and slams back
 *   Terminal.Command.Gravity.Normal     back to normal (removes what terminals asked)
 *   Terminal.Command.Gravity.Toggle     off <-> normal
 * Requests are made under the source "Terminals": the worst request wins, so a gravity
 * incident still keeps an area weightless whatever the terminal says (the status shows it).
 */
namespace TerminalsZeroGravityTags
{
	TERMINALSZEROGRAVITYBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Gravity);
	TERMINALSZEROGRAVITYBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Gravity_Off);
	TERMINALSZEROGRAVITYBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Gravity_Unstable);
	TERMINALSZEROGRAVITYBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Gravity_Normal);
	TERMINALSZEROGRAVITYBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Gravity_Toggle);
}

UCLASS()
class TERMINALSZEROGRAVITYBRIDGE_API UTerminalGravityHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalGravityHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;

	/** Source name of the terminals' requests. */
	static const FName RequestSource;

	/** Saved value key of an area. */
	static FName ValueKey(const FGameplayTag& Area);
};

/**
 * PROJECT GLUE between Terminals and ZeroGravity: registers the gravity commands and re-applies
 * what terminals switched after a level start or a load (gravity requests are not saved by
 * ZeroGravity itself).
 */
UCLASS()
class TERMINALSZEROGRAVITYBRIDGE_API UTerminalsZeroGravityBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void ReapplySaved();

	TWeakObjectPtr<UTerminalSubsystem> BoundTerminals;

	UPROPERTY()
	TObjectPtr<UTerminalCommandHandler> Handler;
};
