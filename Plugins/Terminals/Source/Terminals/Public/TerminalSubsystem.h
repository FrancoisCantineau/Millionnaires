#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "TerminalTypes.h"
#include "TerminalSubsystem.generated.h"

class ATerminalActor;
class UTerminalCommandHandler;
class UTerminalCredentialProvider;
struct FEventContext;

USTRUCT()
struct TERMINALS_API FTerminalSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FName> UnlockedLocks;

	UPROPERTY()
	TArray<FName> ReadDocuments;

	UPROPERTY()
	FGameplayTagContainer Knowledge;

	/** Free values kept for bridges (what a terminal switched: gravity, seals...). */
	UPROPERTY()
	TMap<FName, int32> Values;

	/** Free texts kept for bridges (ids of what a terminal started...). */
	UPROPERTY()
	TMap<FName, FString> Texts;

	/** Logged-in account per terminal ("TerminalId" -> account id). */
	UPROPERTY()
	TMap<FName, FName> Sessions;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTerminalKnowledge, FGameplayTag, Knowledge);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTerminalsRestored);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnTerminalRegistered, ATerminalActor*);

/**
 * Shared state of every terminal, for the whole game, saved through SaveFramework (global record
 * "Terminals"): which protected folders / files are open, which files were read, what the player
 * knows, who is logged in where, and small values bridges keep.
 *
 * Also the registry of command handlers and credential providers. Bridges register theirs in
 * their own Initialize (Collection.InitializeDependency<UTerminalSubsystem>() first).
 *
 * Built-in commands (no bridge needed):
 *   Terminal.Command.Lock / Unlock / ToggleLock   the linked actor (ILockableInterface)
 *   Terminal.Command.CallFunction                 calls Function (no parameter) on the linked actor
 *   Terminal.Command.PublishEvent                 publishes Target on the event bus (Name = Link, Magnitude = Value)
 *   Terminal.Command.Learn                        teaches Target
 *
 * Console: terminal.list, terminal.learn <tag>, terminal.unlock <lock id>, terminal.reset.
 */
UCLASS()
class TERMINALS_API UTerminalSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static UTerminalSubsystem* Get(const UObject* WorldContextObject);

	// ---- Handlers ------------------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Terminals")
	void RegisterHandler(UTerminalCommandHandler* Handler);

	UFUNCTION(BlueprintCallable, Category = "Terminals")
	void UnregisterHandler(UTerminalCommandHandler* Handler);

	UFUNCTION(BlueprintCallable, Category = "Terminals")
	void RegisterCredentialProvider(UTerminalCredentialProvider* Provider);

	UFUNCTION(BlueprintCallable, Category = "Terminals")
	void UnregisterCredentialProvider(UTerminalCredentialProvider* Provider);

	/** The most specific handler of Command, or null. */
	UTerminalCommandHandler* FindHandler(const FGameplayTag& Command) const;

	/** Runs a command (handler, then Event.Terminal.Command on the bus). */
	FTerminalCommandResult ExecuteCommand(const FTerminalCommandContext& Context);

	/** Live state of a command (empty if no handler or none to show). */
	FTerminalCommandStatus GetCommandStatus(const FTerminalCommandContext& Context) const;

	/** Lines of a List entry (none if no handler). */
	TArray<FTerminalEntry> GetListEntries(const FTerminalCommandContext& Context) const;

	/** True if a credential provider says User carries Badge. */
	bool HoldsBadge(AActor* User, const FGameplayTag& Badge) const;

	// ---- Knowledge -----------------------------------------------------------------------------

	/** Learns Knowledge here only (no bus event). */
	UFUNCTION(BlueprintCallable, Category = "Terminals")
	void Learn(FGameplayTag Knowledge);

	/** Learns and publishes the knowledge event (Project Settings > Terminals > Knowledge Event Tag),
	 *  so other systems (locks) learn it too. */
	UFUNCTION(BlueprintCallable, Category = "Terminals", meta = (DefaultToSelf = "Sender"))
	void Teach(const FGameplayTagContainer& Knowledge, AActor* Sender);

	UFUNCTION(BlueprintPure, Category = "Terminals")
	bool Knows(FGameplayTag Knowledge) const { return Knowledge.IsValid() && KnownTags.HasTagExact(Knowledge); }

	UFUNCTION(BlueprintPure, Category = "Terminals")
	FGameplayTagContainer GetKnowledge() const { return KnownTags; }

	UPROPERTY(BlueprintAssignable, Category = "Terminals")
	FOnTerminalKnowledge OnKnowledgeLearned;

	// ---- Locks, documents, sessions ------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Terminals")
	bool IsLockOpen(FName LockId) const { return UnlockedLocks.Contains(LockId); }

	UFUNCTION(BlueprintCallable, Category = "Terminals")
	void MarkLockOpen(FName LockId);

	UFUNCTION(BlueprintPure, Category = "Terminals")
	bool IsDocumentRead(FName DocumentKey) const { return ReadDocuments.Contains(DocumentKey); }

	void MarkDocumentRead(FName DocumentKey);

	/** Wrong codes in a row on LockId (not saved). */
	int32 GetFailedAttempts(FName LockId) const { return FailedAttempts.FindRef(LockId); }
	int32 AddFailedAttempt(FName LockId);
	void ClearFailedAttempts(FName LockId) { FailedAttempts.Remove(LockId); }

	/** Real time (FPlatformTime::Seconds) until which LockId refuses codes (not saved). */
	double GetLockoutEnd(FName LockId) const { return LockoutEnds.FindRef(LockId); }
	void SetLockoutEnd(FName LockId, double EndTime) { LockoutEnds.Add(LockId, EndTime); }

	FName GetSessionAccount(FName TerminalId) const { return Sessions.FindRef(TerminalId); }
	void SetSessionAccount(FName TerminalId, FName AccountId);

	// ---- Values kept for bridges ---------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Terminals")
	void SetValue(FName Key, int32 Value) { Values.Add(Key, Value); }

	UFUNCTION(BlueprintCallable, Category = "Terminals")
	void ClearValue(FName Key) { Values.Remove(Key); }

	UFUNCTION(BlueprintPure, Category = "Terminals")
	bool GetValue(FName Key, int32& OutValue) const;

	const TMap<FName, int32>& GetValues() const { return Values; }

	void SetText(FName Key, const FString& Text) { Texts.Add(Key, Text); }
	void ClearText(FName Key) { Texts.Remove(Key); }
	FString GetText(FName Key) const { return Texts.FindRef(Key); }

	/** A save was loaded: bridges re-apply what they keep in values. */
	UPROPERTY(BlueprintAssignable, Category = "Terminals")
	FOnTerminalsRestored OnRestored;

	// ---- Placed terminals ----------------------------------------------------------------------

	void RegisterTerminal(ATerminalActor* Terminal);
	void UnregisterTerminal(ATerminalActor* Terminal);

	UFUNCTION(BlueprintPure, Category = "Terminals")
	TArray<ATerminalActor*> GetTerminals() const;

	/** A terminal started (BeginPlay, level streamed in): bridges set its power. */
	FOnTerminalRegistered OnTerminalRegistered;

	/** New game: forgets everything. */
	UFUNCTION(BlueprintCallable, Category = "Terminals")
	void ResetTerminals();

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	void HandleKnowledgeEvent(const FEventContext& Context);
	void CreateConfiguredExtensions();
	void RegisterBuiltinHandlers();

	UPROPERTY()
	TArray<TObjectPtr<UTerminalCommandHandler>> Handlers;

	UPROPERTY()
	TArray<TObjectPtr<UTerminalCredentialProvider>> CredentialProviders;

	TArray<TWeakObjectPtr<ATerminalActor>> Terminals;

	TSet<FName> UnlockedLocks;
	TSet<FName> ReadDocuments;
	FGameplayTagContainer KnownTags;
	TMap<FName, int32> Values;
	TMap<FName, FString> Texts;
	TMap<FName, FName> Sessions;
	TMap<FName, int32> FailedAttempts;
	TMap<FName, double> LockoutEnds;

	FGameplayTag KnowledgeEventTag;
	FDelegateHandle KnowledgeHandle;
};
