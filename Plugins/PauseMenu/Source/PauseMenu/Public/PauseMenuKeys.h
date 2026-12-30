#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "UObject/Object.h"
#include "PauseMenuKeys.generated.h"

class UInputMappingContext;
struct FEnhancedActionKeyMapping;

/** One key the player can change. */
struct FPauseMenuKeyRow
{
	/** Kept with the player's choices: action (and direction) | original key. */
	FString Id;
	FText Label;
	FKey Default;
	FKey Current;
	/** The button to hold with it. Invalid: none. */
	FKey HeldKey;

	/** Where it is written: index of the context, index of the mapping. */
	TArray<TPair<int32, int32>> Mappings;

	/** A key read elsewhere than in a mapping context: called with each new key. */
	TFunction<void(const FKey&)> Apply;
};

/**
 * The keys of the game's mapping contexts, changed by the player.
 *
 * Writes the new keys in the contexts in memory (never saved: the original keys are put back when the
 * game ends), so every plugin that adds or reads those contexts follows without knowing it, and the key
 * names shown on screen too. The same action on the same key in two contexts is a single row.
 *
 * Giving an action a key already taken swaps the two.
 */
UCLASS()
class PAUSEMENU_API UPauseMenuKeys : public UObject
{
	GENERATED_BODY()

public:
	/** Reads the contexts of the settings, then puts the player's keys. */
	void Start();
	/** Puts the original keys back. */
	void Stop();

	/** The keys of one more context, whoever made it. Twice is harmless. */
	void AddContext(UInputMappingContext* Context);

	/** A key kept outside the mapping contexts (a setting...). Apply is called at once if the player changed it. */
	void AddExternalKey(FName Id, const FText& Label, const FKey& Default, TFunction<void(const FKey&)> Apply);
	/** Puts its original key back. */
	void RemoveExternalKey(FName Id);

	const TArray<FPauseMenuKeyRow>& GetRows() const { return Rows; }
	const FPauseMenuKeyRow* Find(const FString& Id) const;

	/** Empty text, or what else changed. The key must be one IsAllowed accepts. */
	FText SetKey(const FString& Id, const FKey& Key);

	/** A button (not a stick), of the right device, that does not open the menu. */
	static bool IsAllowed(const FKey& Key, bool bGamepad);

	void ResetAll();

private:
	static FString GetPart(const FEnhancedActionKeyMapping& Mapping);
	static FText MakeLabel(const FString& ActionName, const FString& Part);

	/** False if there is nothing new in it. */
	bool ReadContext(UInputMappingContext* Context);
	void WriteChoices();
	void Write(FPauseMenuKeyRow& Row, const FKey& Key);
	/** The key kept for the row, else its own. */
	FKey GetChosenKey(const FPauseMenuKeyRow& Row) const;
	void RememberChanges() const;
	void RefreshInput() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputMappingContext>> Contexts;

	TArray<FPauseMenuKeyRow> Rows;
};
