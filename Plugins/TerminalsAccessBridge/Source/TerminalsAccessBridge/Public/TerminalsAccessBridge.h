#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TerminalCommandHandler.h"
#include "TerminalsAccessBridge.generated.h"

class UAccessSubsystem;
class UTerminalSubsystem;

/**
 * Terminal commands on Access Locks (UAccessLockComponent on the linked actor) [Link]:
 *   Terminal.Command.Access.Unlock   opens it remotely (method Access.Method.Remote)
 *   Terminal.Command.Access.Lock     locks it again (relockable locks only)
 */
namespace TerminalsAccessTags
{
	TERMINALSACCESSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Access);
	TERMINALSACCESSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Access_Unlock);
	TERMINALSACCESSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Access_Lock);
}

UCLASS()
class TERMINALSACCESSBRIDGE_API UTerminalAccessLockHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalAccessLockHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;
};

/** A badge is carried when one of the user's inventories holds an item whose Key fragment opens the badge id. */
UCLASS()
class TERMINALSACCESSBRIDGE_API UTerminalKeyBadgeProvider : public UTerminalCredentialProvider
{
	GENERATED_BODY()

public:
	virtual bool HoldsBadge_Implementation(AActor* User, FGameplayTag Badge) const override;
};

/**
 * PROJECT GLUE between Terminals and AccessControl: registers the handler and the badge
 * provider above, and copies what the locks know (codes from notes, voice logs) into the
 * terminals after a load (live learning already goes through the event bus).
 */
UCLASS()
class TERMINALSACCESSBRIDGE_API UTerminalsAccessBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void SyncKnowledge();

	TWeakObjectPtr<UAccessSubsystem> Access;
	TWeakObjectPtr<UTerminalSubsystem> Terminals;

	UPROPERTY()
	TObjectPtr<UTerminalCommandHandler> Handler;

	UPROPERTY()
	TObjectPtr<UTerminalCredentialProvider> Provider;
};
