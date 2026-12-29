#include "TerminalTypes.h"

FLinearColor FTerminalTheme::GetPhosphor() const
{
	switch (Palette)
	{
	case ETerminalPalette::Amber: return FLinearColor(1.00f, 0.60f, 0.14f, 1.f);
	case ETerminalPalette::Green: return FLinearColor(0.30f, 1.00f, 0.42f, 1.f);
	case ETerminalPalette::White: return FLinearColor(0.82f, 0.90f, 1.00f, 1.f);
	default: return CustomPhosphor;
	}
}

FLinearColor FTerminalTheme::GetBackground() const
{
	switch (Palette)
	{
	case ETerminalPalette::Amber: return FLinearColor(0.020f, 0.011f, 0.004f, 1.f);
	case ETerminalPalette::Green: return FLinearColor(0.006f, 0.020f, 0.009f, 1.f);
	case ETerminalPalette::White: return FLinearColor(0.010f, 0.013f, 0.020f, 1.f);
	default: return CustomBackground;
	}
}

FTerminalCommandResult FTerminalCommandResult::Open(const FTerminalDocument& InDocument)
{
	FTerminalCommandResult Result;
	Result.bOpenDocument = true;
	Result.Document = InDocument;
	return Result;
}

FTerminalCommandResult FTerminalCommandResult::Ok(const FText& Line)
{
	FTerminalCommandResult Result;
	Result.bSuccess = true;
	if (!Line.IsEmpty())
	{
		Result.Lines.Add(Line);
	}
	return Result;
}

FTerminalCommandResult FTerminalCommandResult::Fail(const FText& Line)
{
	FTerminalCommandResult Result;
	Result.bSuccess = false;
	if (!Line.IsEmpty())
	{
		Result.Lines.Add(Line);
	}
	return Result;
}

FTerminalCommandStatus FTerminalCommandStatus::Make(const FText& InText, bool bInAlert)
{
	FTerminalCommandStatus Status;
	Status.bHasStatus = !InText.IsEmpty();
	Status.Text = InText;
	Status.bAlert = bInAlert;
	return Status;
}

int32 FTerminalScreen::CountBodyChars() const
{
	int32 Count = 0;
	for (const FTerminalLine& Line : Lines)
	{
		Count += Line.Text.Len() + Line.RightText.Len() + 1;
	}
	return Count;
}
