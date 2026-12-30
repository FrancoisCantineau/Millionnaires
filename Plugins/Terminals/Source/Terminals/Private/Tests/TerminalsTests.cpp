#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "TerminalLetterGrid.h"
#include "Testing/GameTestWorld.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckTerminalsLetterGrid, "GameCheck.Terminals.LetterGrid", GameTest::Flags)
bool FGameCheckTerminalsLetterGrid::RunTest(const FString& Parameters)
{
	FTerminalLetterGrid Grid;
	TestTrue(TEXT("starts on A"), Grid.GetCharacter() == TEXT("A"));
	Grid.Move(-1, 0);
	TestTrue(TEXT("left of A is the end of the row"), Grid.GetCharacter() == TEXT("J"));
	Grid.Move(1, 0);
	Grid.Move(0, 1);
	TestTrue(TEXT("under A"), Grid.GetCharacter() == TEXT("K"));
	Grid.Reset();
	Grid.Move(0, -1);
	TestTrue(TEXT("above A: erase"), Grid.GetCell() == FTerminalLetterGrid::ECell::Erase);
	TestTrue(TEXT("nothing to type there"), Grid.GetCharacter().IsEmpty());
	Grid.Move(1, 0);
	TestTrue(TEXT("then validate"), Grid.GetCell() == FTerminalLetterGrid::ECell::Validate);
	Grid.Move(0, 1);
	TestTrue(TEXT("back on the first row, on the right half"), Grid.GetCharacter() == TEXT("F"));

	// Every character of a password can be reached.
	FString Seen;
	Grid.Reset();
	for (int32 Row = 0; Row < FTerminalLetterGrid::LetterRows; ++Row)
	{
		for (int32 Column = 0; Column < FTerminalLetterGrid::Columns; ++Column)
		{
			Seen += Grid.GetCharacter();
			Grid.Move(1, 0);
		}
		Grid.Move(0, 1);
	}
	for (const TCHAR Character : FString(TEXT("ORPHEE-42 CALYPSO2187")))
	{
		TestTrue(FString::Printf(TEXT("has %c"), Character), Seen.Contains(FString::Chr(Character)));
	}
	const TArray<FString> Lines = Grid.Draw(TEXT("ERASE"), TEXT("OK"));
	TestEqual(TEXT("five lines"), Lines.Num(), 5);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
