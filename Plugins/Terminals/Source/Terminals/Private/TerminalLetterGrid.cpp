#include "TerminalLetterGrid.h"

namespace TerminalLetterGridPrivate
{
	/** What passwords and user names are made of. The last one is a space. */
	static const TCHAR* const Letters = TEXT("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-._ ");

	static FString Cell(const FString& Text, bool bSelected)
	{
		return bSelected ? TEXT("[") + Text + TEXT("]") : TEXT(" ") + Text + TEXT(" ");
	}
}

void FTerminalLetterGrid::Move(int32 Right, int32 Down)
{
	Row = (Row + Down + LetterRows + 1) % (LetterRows + 1);
	if (Row == LetterRows)
	{
		// Two wide cells: a step crosses half of the row.
		if (Right != 0)
		{
			Column = Column < Columns / 2 ? Columns / 2 : 0;
		}
		return;
	}
	Column = (Column + Right + Columns) % Columns;
}

FTerminalLetterGrid::ECell FTerminalLetterGrid::GetCell() const
{
	if (Row < LetterRows)
	{
		return ECell::Character;
	}
	return Column < Columns / 2 ? ECell::Erase : ECell::Validate;
}

FString FTerminalLetterGrid::GetCharacter() const
{
	return GetCell() == ECell::Character ? FString::Chr(TerminalLetterGridPrivate::Letters[Row * Columns + Column]) : FString();
}

TArray<FString> FTerminalLetterGrid::Draw(const FString& EraseWord, const FString& ValidateWord) const
{
	using namespace TerminalLetterGridPrivate;
	TArray<FString> Lines;
	for (int32 LineRow = 0; LineRow < LetterRows; ++LineRow)
	{
		FString Line;
		for (int32 LineColumn = 0; LineColumn < Columns; ++LineColumn)
		{
			Line += Cell(FString::Chr(Letters[LineRow * Columns + LineColumn]), LineRow == Row && LineColumn == Column);
		}
		Lines.Add(Line);
	}
	const FString Words = Cell(EraseWord, GetCell() == ECell::Erase) + TEXT("  ") + Cell(ValidateWord, GetCell() == ECell::Validate);
	Lines.Add(Words.RightPad(Columns * 3));
	return Lines;
}
