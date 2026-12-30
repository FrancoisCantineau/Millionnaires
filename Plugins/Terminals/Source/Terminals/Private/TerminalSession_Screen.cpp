// What the session shows: one FTerminalScreen per state (see TerminalSession.cpp for the flow).

#include "TerminalSession.h"

#include "Input/PlayerDevice.h"
#include "TerminalActor.h"
#include "TerminalDefinition.h"
#include "TerminalLetterGrid.h"
#include "TerminalSettings.h"
#include "TerminalStep.h"
#include "TerminalSubsystem.h"
#include "TerminalText.h"

#define LOCTEXT_NAMESPACE "Terminals"

namespace TerminalScreenPrivate
{
	using TerminalText::Txt;

	/** The button's name on a gamepad. */
	static FText Pad(const FKey& Key)
	{
		return PlayerDevice::GetKeyName(Key);
	}
	static FText PadA() { return Pad(EKeys::Gamepad_FaceButton_Bottom); }
	static FText PadB() { return Pad(EKeys::Gamepad_FaceButton_Right); }
}

using namespace TerminalScreenPrivate;

void UTerminalSession::RebuildScreen(bool bAnimateText)
{
	UTexture* KeptPicture = Mode == ETerminalMode::Camera ? Screen.Picture.Get() : nullptr;

	FTerminalScreen Out;
	Out.Header = Definition ? Display(Definition->SystemName) : FString();
	Out.HeaderRight = GetHeaderRight();
	const int32 Rows = GetBodyRows();

	switch (Mode)
	{
	case ETerminalMode::Off:
		Out.bOff = true;
		Out.Header.Reset();
		Out.HeaderRight.Reset();
		break;

	case ETerminalMode::Booting:
		for (const FString& Line : BootLines)
		{
			Out.Lines.Add(FTerminalLine(Line));
		}
		Out.CursorLine = Out.Lines.Num();
		Out.HeaderRight.Reset();
		break;

	case ETerminalMode::Menu:
		BuildMenu(Out);
		break;

	case ETerminalMode::Document:
		BuildDocument(Out);
		break;

	case ETerminalMode::Prompt:
		BuildPrompt(Out);
		break;

	case ETerminalMode::Confirm:
		Out.Lines.Add(FTerminalLine());
		AddWrapped(Out, ConfirmQuestion, ETerminalLineStyle::Bright);
		Out.Lines.Add(FTerminalLine());
		Out.Lines.Add(FTerminalLine(Display(PlayerDevice::IsUsingGamepad()
			? FText::Format(Txt(TEXT("Terminals.YesNo.Pad"), LOCTEXT("YesNoPad", "[{0}] YES   [{1}] NO")), PadA(), PadB())
			: Txt(TEXT("Terminals.YesNo"), LOCTEXT("YesNo", "[Y] YES   [N] NO")))));
		Out.CursorLine = Out.Lines.Num() - 1;
		Out.CursorColumn = Out.Lines.Last().Text.Len() + 1;
		Out.Footer = Display(PlayerDevice::IsUsingGamepad()
			? FText::Format(Txt(TEXT("Terminals.Footer.Confirm.Pad"), LOCTEXT("FooterConfirmPad", "[{0}/{1}] ANSWER")), PadA(), PadB())
			: Txt(TEXT("Terminals.Footer.Confirm"), LOCTEXT("FooterConfirm", "[Y/N] ANSWER")));
		break;

	case ETerminalMode::Busy:
	{
		const int32 Dots = FMath::FloorToInt(ModeTime * 4.f) % 4;
		Out.Lines.Add(FTerminalLine());
		Out.Lines.Add(FTerminalLine(BusyText + FString::ChrN(Dots, TEXT('.')), ETerminalLineStyle::Bright));
		break;
	}

	case ETerminalMode::Message:
		Out.Lines.Add(FTerminalLine());
		for (const FString& Line : MessageLines)
		{
			Out.Lines.Add(FTerminalLine(Line, MessageStyle));
		}
		Out.Lines.Add(FTerminalLine());
		Out.Lines.Add(FTerminalLine(Display(PlayerDevice::IsUsingGamepad()
			? FText::Format(Txt(TEXT("Terminals.AnyKey.Pad"), LOCTEXT("AnyKeyPad", "PRESS {0}")), PadA())
			: Txt(TEXT("Terminals.AnyKey"), LOCTEXT("AnyKey", "PRESS ANY KEY"))), ETerminalLineStyle::Dim));
		Out.CursorLine = Out.Lines.Num() - 1;
		Out.CursorColumn = Out.Lines.Last().Text.Len() + 1;
		break;

	case ETerminalMode::Camera:
		BuildCamera(Out);
		Out.Picture = KeptPicture;
		break;

	case ETerminalMode::Step:
		if (ActiveStep)
		{
			Out.Lines = ActiveStep->BuildLines(this);
			const FText Footer = ActiveStep->GetFooter();
			Out.Footer = Display(!Footer.IsEmpty() ? Footer : (PlayerDevice::IsUsingGamepad()
				? FText::Format(Txt(TEXT("Terminals.Footer.Step.Pad"), LOCTEXT("FooterStepPad", "[{0}] ABORT")), PadB())
				: Txt(TEXT("Terminals.Footer.Step"), LOCTEXT("FooterStep", "[ESC] ABORT"))));
		}
		break;

	case ETerminalMode::SignalLost:
	{
		const int32 Middle = Rows / 2 - 1;
		for (int32 i = 0; i < Middle; ++i)
		{
			Out.Lines.Add(FTerminalLine());
		}
		const FString Lost = Display(Txt(TEXT("Terminals.SignalLost"), LOCTEXT("SignalLost", "*** SIGNAL LOST ***")));
		const int32 Pad = FMath::Max(0, (GetColumns() - Lost.Len()) / 2);
		Out.Lines.Add(FTerminalLine(FString::ChrN(Pad, TEXT(' ')) + Lost, ETerminalLineStyle::Alert));
		Out.Header.Reset();
		Out.HeaderRight.Reset();
		break;
	}
	}

	// Keep to the body rows (menus and documents scroll themselves).
	if (Out.Lines.Num() > Rows)
	{
		Out.Lines.SetNum(Rows);
		Out.CursorLine = FMath::Min(Out.CursorLine, Rows - 1);
	}

	Screen = MoveTemp(Out);
	if (bAnimateText)
	{
		RevealedChars = 0.f;
	}
}

void UTerminalSession::BuildMenu(FTerminalScreen& Out)
{
	const FTerminalPage* Page = GetCurrentPage();
	if (!Page)
	{
		Out.Lines.Add(FTerminalLine(Display(Txt(TEXT("Terminals.NoSystem"), LOCTEXT("NoSystem", "NO OPERATING SYSTEM"))), ETerminalLineStyle::Alert));
		Out.CursorLine = 1;
		return;
	}

	const UTerminalSubsystem* Subsystem = GetTerminalSubsystem();
	TArray<FTerminalLine> Top;
	if (!Page->Title.IsEmpty())
	{
		for (const FString& Line : Wrap(Display(Page->Title)))
		{
			Top.Add(FTerminalLine(Line, ETerminalLineStyle::Bright));
		}
		Top.Add(FTerminalLine(FString::ChrN(FMath::Min(GetColumns(), Top.Last().Text.Len()), TEXT('=')), ETerminalLineStyle::Dim));
	}
	if (!Page->Body.IsEmpty())
	{
		for (const FString& Line : Wrap(Display(Page->Body)))
		{
			Top.Add(FTerminalLine(Line, ETerminalLineStyle::Normal));
		}
	}
	Top.Add(FTerminalLine());

	const TArray<FVisibleEntry> Entries = GetVisibleEntries();
	const int32 Selected = Entries.Num() > 0 ? FMath::Clamp(SelectionByPage.FindRef(GetCurrentPageId()), 0, Entries.Num() - 1) : 0;
	const FString LockedText = Display(Txt(TEXT("Terminals.Locked"), LOCTEXT("Locked", "LOCKED")));
	const FString UnreadText = Display(Txt(TEXT("Terminals.Unread"), LOCTEXT("Unread", "NEW")));

	TArray<FTerminalLine> EntryLines;
	for (int32 i = 0; i < Entries.Num(); ++i)
	{
		const FVisibleEntry& Visible = Entries[i];
		const FTerminalEntry& Entry = Visible.Entry;
		const FString Number = i < 9 ? FString::Printf(TEXT("%d. "), i + 1) : TEXT("   ");
		FString Label = Number + Display(Entry.Label);

		FString Right;
		ETerminalLineStyle RightStyle = ETerminalLineStyle::Normal;
		const FName LockKey = MakeLockKey(Entry.Lock, FString::Printf(TEXT("%s.e%d"), *GetCurrentPageId().ToString(), Visible.Index));
		if (Visible.Index != INDEX_NONE && !IsEntryOpen(Entry, LockKey))
		{
			Right = TEXT("[") + LockedText + TEXT("]");
			RightStyle = ETerminalLineStyle::Dim;
		}
		else if (Entry.Kind == ETerminalEntryKind::Command && Entry.Command.bShowStatus && Subsystem)
		{
			const FTerminalCommandStatus Status = Subsystem->GetCommandStatus(MakeCommandContext(Entry.Command));
			if (Status.bHasStatus)
			{
				Right = Display(Status.Text);
				RightStyle = Status.bAlert ? ETerminalLineStyle::Alert : ETerminalLineStyle::Normal;
			}
		}
		else if (Entry.Kind == ETerminalEntryKind::Document && Subsystem && !Subsystem->IsDocumentRead(MakeDocumentKey(Entry.Target)))
		{
			Right = TEXT("[") + UnreadText + TEXT("]");
			RightStyle = ETerminalLineStyle::Bright;
		}
		else if (Entry.Kind == ETerminalEntryKind::Page)
		{
			Label += TEXT(" /");
		}

		FTerminalLine Line(PadWithStatus(Label, Right), i == Selected ? ETerminalLineStyle::Inverse : ETerminalLineStyle::Normal);
		Line.RightText = Right;
		Line.RightStyle = i == Selected ? ETerminalLineStyle::Inverse : RightStyle;
		EntryLines.Add(Line);
	}

	// Scroll the entries so the selection stays visible under the page text.
	const int32 Rows = GetBodyRows();
	const int32 TopRows = FMath::Min(Top.Num(), FMath::Max(2, Rows / 2));
	Top.SetNum(TopRows);
	const int32 EntryRows = FMath::Max(1, Rows - TopRows);
	int32 First = 0;
	if (EntryLines.Num() > EntryRows)
	{
		First = FMath::Clamp(Selected - EntryRows / 2, 0, EntryLines.Num() - EntryRows);
	}
	Out.Lines = Top;
	for (int32 i = First; i < EntryLines.Num() && i < First + EntryRows; ++i)
	{
		Out.Lines.Add(EntryLines[i]);
	}
	Out.Footer = Display(PlayerDevice::IsUsingGamepad()
		? FText::Format(Txt(TEXT("Terminals.Footer.Menu.Pad"), LOCTEXT("FooterMenuPad", "[UP/DOWN] SELECT  [{0}] OPEN  [{1}] BACK")), PadA(), PadB())
		: Txt(TEXT("Terminals.Footer.Menu"), LOCTEXT("FooterMenu", "[UP/DOWN] SELECT  [ENTER] OPEN  [BACKSPACE] BACK")));
}

void UTerminalSession::BuildDocument(FTerminalScreen& Out)
{
	const FTerminalDocument* Doc = OpenDocumentId.IsNone() ? &LiveDocument : (Definition ? Definition->FindDocument(OpenDocumentId) : nullptr);
	if (!Doc)
	{
		return;
	}
	TArray<FTerminalLine> All;
	auto AddField = [this, &All](const FText& Label, const FText& Value)
	{
		if (!Value.IsEmpty())
		{
			for (const FString& Line : Wrap(Display(Label) + TEXT(" ") + Display(Value)))
			{
				All.Add(FTerminalLine(Line, ETerminalLineStyle::Dim));
			}
		}
	};
	AddField(Txt(TEXT("Terminals.From"), LOCTEXT("From", "FROM:")), Doc->From);
	AddField(Txt(TEXT("Terminals.Date"), LOCTEXT("Date", "DATE:")), Doc->Date);
	for (const FString& Line : Wrap(Display(Doc->Title)))
	{
		All.Add(FTerminalLine(Line, ETerminalLineStyle::Bright));
	}
	All.Add(FTerminalLine(FString::ChrN(GetColumns(), TEXT('-')), ETerminalLineStyle::Dim));
	for (const FString& Line : Wrap(Display(Doc->Body)))
	{
		All.Add(FTerminalLine(Line));
	}

	const int32 Rows = GetBodyRows();
	const int32 MaxScroll = FMath::Max(0, All.Num() - Rows);
	DocumentScroll = FMath::Clamp(DocumentScroll, 0, MaxScroll);
	for (int32 i = DocumentScroll; i < All.Num() && i < DocumentScroll + Rows; ++i)
	{
		Out.Lines.Add(All[i]);
	}
	if (MaxScroll > 0)
	{
		Out.HeaderRight = FString::Printf(TEXT("%d-%d / %d"), DocumentScroll + 1, FMath::Min(All.Num(), DocumentScroll + Rows), All.Num());
	}
	Out.Footer = Display(PlayerDevice::IsUsingGamepad()
		? FText::Format(Txt(TEXT("Terminals.Footer.Document.Pad"), LOCTEXT("FooterDocumentPad", "[UP/DOWN] SCROLL  [{0}] BACK")), PadB())
		: Txt(TEXT("Terminals.Footer.Document"), LOCTEXT("FooterDocument", "[UP/DOWN] SCROLL  [BACKSPACE] BACK")));
}

void UTerminalSession::BuildPrompt(FTerminalScreen& Out)
{
	const UTerminalSubsystem* Subsystem = GetTerminalSubsystem();
	Out.Lines.Add(FTerminalLine());

	FString Label;
	if (PromptKind == EPromptKind::Code)
	{
		AddWrapped(Out, Display(Txt(TEXT("Terminals.Protected"), LOCTEXT("Protected", "PROTECTED:"))) + TEXT(" ") + PromptTitle, ETerminalLineStyle::Bright);
		Label = Display(Txt(TEXT("Terminals.EnterCode"), LOCTEXT("EnterCode", "PASSWORD:")));
	}
	else
	{
		AddWrapped(Out, Display(Txt(TEXT("Terminals.LoginTitle"), LOCTEXT("LoginTitle", "IDENTIFICATION REQUIRED"))), ETerminalLineStyle::Bright);
		if (PromptKind == EPromptKind::Password)
		{
			Out.Lines.Add(FTerminalLine());
			Out.Lines.Add(FTerminalLine(Display(Txt(TEXT("Terminals.UserName"), LOCTEXT("UserName", "USER:"))) + TEXT(" ") + PromptTitle));
		}
		Label = PromptKind == EPromptKind::UserName
			? Display(Txt(TEXT("Terminals.UserName"), LOCTEXT("UserName", "USER:")))
			: Display(Txt(TEXT("Terminals.Password"), LOCTEXT("Password", "PASSWORD:")));
	}
	Out.Lines.Add(FTerminalLine());

	if (!PromptLock.Hint.IsEmpty())
	{
		AddWrapped(Out, Display(Txt(TEXT("Terminals.Hint"), LOCTEXT("Hint", "HINT:"))) + TEXT(" ") + Display(PromptLock.Hint), ETerminalLineStyle::Dim);
		Out.Lines.Add(FTerminalLine());
	}

	// Passwords are masked; user names are shown.
	const FString Shown = PromptKind == EPromptKind::UserName ? Display(Typed) : FString::ChrN(Typed.Len(), TEXT('*'));
	Out.Lines.Add(FTerminalLine(Label + TEXT(" ") + Shown));
	Out.CursorLine = Out.Lines.Num() - 1;
	Out.CursorColumn = Out.Lines.Last().Text.Len();

	const bool bPad = PlayerDevice::IsUsingGamepad();
	if (bPad)
	{
		Out.Lines.Add(FTerminalLine());
		const FTerminalLetterGrid First;
		for (const FString& Line : (Letters ? *Letters : First).Draw(Display(Txt(TEXT("Terminals.Letters.Erase"), LOCTEXT("LettersErase", "ERASE"))),
			Display(Txt(TEXT("Terminals.Letters.Validate"), LOCTEXT("LettersValidate", "VALIDATE")))))
		{
			Out.Lines.Add(FTerminalLine(Line));
		}
	}

	if (!PromptError.IsEmpty())
	{
		Out.Lines.Add(FTerminalLine());
		AddWrapped(Out, PromptError, ETerminalLineStyle::Alert);
	}

	const bool bCanComplete = UTerminalSettings::Get()->bOfferKnownCodes && PromptKind != EPromptKind::UserName
		&& PromptLock.CodeKnowledge.IsValid() && Subsystem && Subsystem->Knows(PromptLock.CodeKnowledge);
	if (bCanComplete)
	{
		Out.Lines.Add(FTerminalLine());
		AddWrapped(Out, Display(bPad
			? FText::Format(Txt(TEXT("Terminals.KnownCode.Pad"), LOCTEXT("KnownCodePad", "[{0}] TYPE THE CODE YOU FOUND")), Pad(EKeys::Gamepad_FaceButton_Top))
			: Txt(TEXT("Terminals.KnownCode"), LOCTEXT("KnownCode", "[TAB] TYPE THE CODE YOU FOUND"))), ETerminalLineStyle::Dim);
	}
	Out.Footer = Display(bPad
		? FText::Format(Txt(TEXT("Terminals.Footer.Prompt.Pad"), LOCTEXT("FooterPromptPad", "[{0}] TYPE  [{1}] ERASE  [{2}] CANCEL")), PadA(), Pad(EKeys::Gamepad_FaceButton_Left), PadB())
		: Txt(TEXT("Terminals.Footer.Prompt"), LOCTEXT("FooterPrompt", "[ENTER] VALIDATE  [ESC] CANCEL")));
}

void UTerminalSession::BuildCamera(FTerminalScreen& Out)
{
	const TArray<FName> Links = GetCameraLinks();
	const int32 Index = Links.IndexOfByKey(CameraLink);
	Out.Header = Display(FString::Printf(TEXT("CAM %02d  %s"), Index + 1, *CameraLink.ToString()));
	Out.HeaderRight = FMath::Fmod(ModeTime, 1.f) < 0.6f ? Display(Txt(TEXT("Terminals.Rec"), LOCTEXT("Rec", "REC"))) + TEXT(" *") : FString();
	Out.Footer = Display(PlayerDevice::IsUsingGamepad()
		? FText::Format(Txt(TEXT("Terminals.Footer.Camera.Pad"), LOCTEXT("FooterCameraPad", "[LEFT/RIGHT] CAMERA  [{0}] BACK")), PadB())
		: Txt(TEXT("Terminals.Footer.Camera"), LOCTEXT("FooterCamera", "[LEFT/RIGHT] CAMERA  [BACKSPACE] BACK")));
}

#undef LOCTEXT_NAMESPACE
