#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "TerminalTypes.h"
#include "TerminalSettings.generated.h"

class UContextDataAsset;
class UFont;
class UTerminalCommandHandler;
class UTerminalCredentialProvider;
class USoundBase;

/** Project Settings > Game > Terminals. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Terminals"))
class TERMINALS_API UTerminalSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UTerminalSettings();

	static const UTerminalSettings* Get() { return GetDefault<UTerminalSettings>(); }

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Theme of terminals whose definition does not override it. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FTerminalTheme DefaultTheme;

	/** Monospaced font. Empty = the engine's mono font. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	TSoftObjectPtr<UFont> Font;

	/** Typeface of Font (empty = its default). */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FName FontTypeface;

	/** Context pushed on the player while using a terminal (camera on the screen, movement locked,
	 *  gameplay actions blocked). A terminal can override it. */
	UPROPERTY(Config, EditAnywhere, Category = "Use")
	TSoftObjectPtr<UContextDataAsset> DefaultContext;

	/** A password the player has learned in the world (Code Knowledge) can be typed with Tab.
	 *  Off = the player must remember or note the code himself. */
	UPROPERTY(Config, EditAnywhere, Category = "Use")
	bool bOfferKnownCodes = true;

	/** Bus events that throw the user out of the terminal when he is their Sender or Instigator
	 *  (went down, blacked out, got hit...). Names, so that the plugin that publishes them may be off. */
	UPROPERTY(Config, EditAnywhere, Category = "Use")
	TArray<FName> ExitOnEvents = { TEXT("Event.Crew.MemberDown"), TEXT("Event.Player.KnockedOut"), TEXT("Event.Ending.Begins") };

	/** "PROCESSING..." time of a command that does not set its own. */
	UPROPERTY(Config, EditAnywhere, Category = "Use", meta = (ClampMin = "0.0"))
	float DefaultCommandDelay = 0.8f;

	/** Below this signal quality (interference) the terminal can drop the connection: the screen
	 *  shows SIGNAL LOST and what was being typed is lost. */
	UPROPERTY(Config, EditAnywhere, Category = "Use", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SignalLossThreshold = 0.35f;

	/** Bus event teaching knowledge (published when a file teaches, listened to learn). */
	UPROPERTY(Config, EditAnywhere, Category = "Knowledge")
	FName KnowledgeEventTag = TEXT("Event.Knowledge.Learned");

	/** Command handlers created at start (Blueprint handlers of the game). */
	UPROPERTY(Config, EditAnywhere, Category = "Extensions")
	TArray<TSoftClassPtr<UTerminalCommandHandler>> HandlerClasses;

	/** Credential providers created at start. */
	UPROPERTY(Config, EditAnywhere, Category = "Extensions")
	TArray<TSoftClassPtr<UTerminalCredentialProvider>> CredentialProviderClasses;

	/** Sounds of terminals that do not set their own. */
	UPROPERTY(Config, EditAnywhere, Category = "Sound")
	TSoftObjectPtr<USoundBase> KeySound;

	UPROPERTY(Config, EditAnywhere, Category = "Sound")
	TSoftObjectPtr<USoundBase> HumSound;

	UPROPERTY(Config, EditAnywhere, Category = "Sound")
	TSoftObjectPtr<USoundBase> BootSound;

	UPROPERTY(Config, EditAnywhere, Category = "Sound")
	TSoftObjectPtr<USoundBase> AcceptSound;

	UPROPERTY(Config, EditAnywhere, Category = "Sound")
	TSoftObjectPtr<USoundBase> DenySound;

	UPROPERTY(Config, EditAnywhere, Category = "Sound")
	TSoftObjectPtr<USoundBase> AlarmSound;
};
