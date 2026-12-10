#include "TerminalStep.h"

#include "TerminalSession.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "Terminals"

void UTerminalStep::Begin_Implementation(UTerminalSession* Session)
{
}

ETerminalStepState UTerminalStep::Tick_Implementation(UTerminalSession* Session, float DeltaSeconds)
{
	return ETerminalStepState::Succeeded;
}

ETerminalStepState UTerminalStep::HandleKey_Implementation(UTerminalSession* Session, ETerminalKey Key, const FString& Char)
{
	return ETerminalStepState::Running;
}

TArray<FTerminalLine> UTerminalStep::BuildLines_Implementation(const UTerminalSession* Session) const
{
	return TArray<FTerminalLine>();
}

FText UTerminalStep::GetFooter_Implementation() const
{
	return FText::GetEmpty();
}

// ---------------------------------------------------------------------------------------------

void UTerminalStep_Wait::Begin_Implementation(UTerminalSession* Session)
{
	Elapsed = 0.f;
}

ETerminalStepState UTerminalStep_Wait::Tick_Implementation(UTerminalSession* Session, float DeltaSeconds)
{
	Elapsed += DeltaSeconds;
	return Elapsed >= Seconds ? ETerminalStepState::Succeeded : ETerminalStepState::Running;
}

TArray<FTerminalLine> UTerminalStep_Wait::BuildLines_Implementation(const UTerminalSession* Session) const
{
	TArray<FTerminalLine> Lines;
	if (!Session)
	{
		return Lines;
	}
	const FText Title = Message.IsEmpty() ? GameText::Get(TEXT("Terminals.Step.Wait"), LOCTEXT("StepWait", "PLEASE WAIT")) : Message;
	for (const FString& Line : Session->Wrap(Session->Display(Title)))
	{
		Lines.Add(FTerminalLine(Line, ETerminalLineStyle::Bright));
	}
	Lines.Add(FTerminalLine());

	const float Alpha = FMath::Clamp(Elapsed / FMath::Max(0.1f, Seconds), 0.f, 1.f);
	const int32 Width = FMath::Max(10, Session->GetColumns() - 8);
	const int32 Filled = FMath::RoundToInt(Alpha * Width);
	Lines.Add(FTerminalLine(FString::Printf(TEXT("[%s%s] %3d%%"), *FString::ChrN(Filled, TEXT('#')), *FString::ChrN(Width - Filled, TEXT('.')),
		FMath::RoundToInt(Alpha * 100.f))));
	Lines.Add(FTerminalLine());

	const int32 Shown = LogLines.Num() > 0 ? FMath::Clamp(FMath::FloorToInt(Alpha * LogLines.Num()) + 1, 0, LogLines.Num()) : 0;
	for (int32 i = 0; i < Shown; ++i)
	{
		Lines.Add(FTerminalLine(Session->Display(LogLines[i]), ETerminalLineStyle::Dim));
	}
	return Lines;
}

#undef LOCTEXT_NAMESPACE
