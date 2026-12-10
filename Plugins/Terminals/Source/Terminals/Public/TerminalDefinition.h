#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "TerminalTypes.h"
#include "TerminalDefinition.generated.h"

/**
 * What a terminal holds: its pages (menus, folders), files, accounts and look. Several placed
 * terminals can share one definition (every cabin console of a deck); what differs per place
 * (linked doors, cameras, zone) is set on the placed ATerminalActor.
 *
 * Writing one: a start page whose entries open other pages (folders), documents (mails, logs),
 * cameras or commands. Protect a folder, a file or a command with a Lock (a password found in
 * the world, or rights given by an account / a badge). Files can teach knowledge (door codes,
 * clues, a hidden menu revealed by RevealedByKnowledge).
 */
UCLASS(BlueprintType)
class TERMINALS_API UTerminalDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Top-left of the header bar ("HELIOS SYSTEMS - ENGINEERING"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal")
	FText SystemName;

	/** Printed one by one when the terminal boots. Empty = straight to the start page. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal", meta = (MultiLine = true))
	TArray<FText> BootLines;

	/** Page shown first. None = the first page. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal")
	FName StartPage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal", meta = (TitleProperty = "Id"))
	TArray<FTerminalPage> Pages;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal", meta = (TitleProperty = "Id"))
	TArray<FTerminalDocument> Documents;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accounts", meta = (TitleProperty = "UserName"))
	TArray<FTerminalAccount> Accounts;

	/** The login prompt comes before anything else. Off = guests see the start page. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accounts")
	bool bRequireLogin = false;

	/** Rights of a session nobody logged in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accounts")
	FGameplayTagContainer GuestRights;

	/** A badge carried by the user logs its account in when the terminal is opened. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accounts")
	bool bBadgeLogin = true;

	/** Uses Theme instead of Project Settings > Terminals > Default Theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	bool bOverrideTheme = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (EditCondition = "bOverrideTheme"))
	FTerminalTheme Theme;

	const FTerminalPage* FindPage(FName Id) const;
	const FTerminalDocument* FindDocument(FName Id) const;
	const FTerminalAccount* FindAccountByName(const FString& UserName) const;
	const FTerminalAccount* FindAccount(FName Id) const;
	FName GetStartPageId() const;
	const FTerminalTheme& GetTheme() const;

#if WITH_EDITOR
	/** Missing pages / documents / cameras, duplicate ids. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
