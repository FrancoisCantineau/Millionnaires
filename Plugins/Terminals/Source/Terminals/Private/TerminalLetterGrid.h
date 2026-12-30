#pragma once

#include "CoreMinimal.h"

/**
 * Letters to pick one by one where a terminal wants something typed and the player holds a gamepad.
 * Four rows of ten characters, then a row with two words: erase and validate.
 */
class FTerminalLetterGrid
{
public:
	enum class ECell : uint8 { Character, Erase, Validate };

	static constexpr int32 Columns = 10;
	static constexpr int32 LetterRows = 4;

	void Reset() { Row = 0; Column = 0; }

	/** Goes round at the edges. */
	void Move(int32 Right, int32 Down);

	ECell GetCell() const;
	/** Empty on the last row. */
	FString GetCharacter() const;

	/** One line per row; the cell in use is between brackets. Every line has the same length. */
	TArray<FString> Draw(const FString& EraseWord, const FString& ValidateWord) const;

private:
	int32 Row = 0;
	int32 Column = 0;
};
