#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Object.h"
#include "TerminalTypes.h"
#include "TerminalCommandHandler.generated.h"

/**
 * Runs terminal commands for another system. Bridge plugins create one per system they drive
 * (power, doors, gravity, elevators...) and register it in UTerminalSubsystem; a game can also
 * write one in Blueprint and list it in Project Settings > Terminals > Handler Classes.
 *
 * The subsystem picks, for a command tag, the handler listing the most specific matching tag
 * (a handler for Terminal.Command.Ship.Power wins over one for Terminal.Command.Ship for
 * Terminal.Command.Ship.Power.Cut). A command nobody handles is still published on the bus
 * (Event.Terminal.Command) and answers "COMMAND SENT".
 */
UCLASS(Abstract, Blueprintable)
class TERMINALS_API UTerminalCommandHandler : public UObject
{
	GENERATED_BODY()

public:
	/** Command tags handled (and their children). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminal", meta = (Categories = "Terminal.Command"))
	FGameplayTagContainer Commands;

	/** Runs the command. */
	UFUNCTION(BlueprintNativeEvent, Category = "Terminal")
	FTerminalCommandResult Execute(const FTerminalCommandContext& Context);

	/** Live state shown at the end of the command's line. Called twice a second while visible: keep it cheap. */
	UFUNCTION(BlueprintNativeEvent, Category = "Terminal")
	FTerminalCommandStatus GetStatus(const FTerminalCommandContext& Context) const;

	/** The menu lines a List entry of this command becomes: usually Command entries, with a Confirm
	 *  question. Called twice a second while visible: keep it cheap. */
	UFUNCTION(BlueprintNativeEvent, Category = "Terminal")
	TArray<FTerminalEntry> GetListEntries(const FTerminalCommandContext& Context) const;

	/** How specific this handler is for Tag (depth of its best matching tag), -1 if it does not handle it. */
	int32 GetMatchDepth(const FGameplayTag& Tag) const;

	virtual UWorld* GetWorld() const override;
};

/**
 * Tells whether a user carries a badge (key id). Lets an account log in by itself when its
 * badge is in the player's pockets (the badge of a dead officer opens his account). Registered
 * by a bridge (the AccessControl bridge reads key items) or listed in Project Settings.
 */
UCLASS(Abstract, Blueprintable)
class TERMINALS_API UTerminalCredentialProvider : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Terminal")
	bool HoldsBadge(AActor* User, FGameplayTag Badge) const;

	virtual UWorld* GetWorld() const override;
};
