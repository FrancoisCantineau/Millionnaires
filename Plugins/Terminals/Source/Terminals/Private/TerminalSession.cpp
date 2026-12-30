#include "TerminalSession.h"

#include "Event/GameplayEventBus.h"
#include "Input/PlayerDevice.h"
#include "TerminalActor.h"
#include "TerminalDefinition.h"
#include "TerminalLetterGrid.h"
#include "TerminalSettings.h"
#include "TerminalStep.h"
#include "TerminalSubsystem.h"
#include "TerminalTags.h"
#include "TerminalsLog.h"
#include "TerminalText.h"

#include "Engine/World.h"
#include "HAL/PlatformTime.h"

#define LOCTEXT_NAMESPACE "Terminals"

namespace TerminalSessionPrivate
{
	// Texts (Project Settings > Game Texts, keys listed in the README).
	using TerminalText::Txt;

	static FString Normalize(const FString& Code)
	{
		return Code.TrimStartAndEnd().ToUpper();
	}

	/** Seconds a short "ACCESS GRANTED" / "WELCOME" stays before going on. */
	static constexpr float ShortPause = 0.7f;
	static constexpr float StatusInterval = 0.5f;
	static constexpr float BootHold = 0.6f;
	static constexpr float SignalLostSeconds = 1.8f;
	static constexpr float DeadSignal = 0.02f;
	static constexpr float PowerOnSeconds = 0.35f;
	static constexpr float PowerOffSeconds = 0.25f;
}

using namespace TerminalSessionPrivate;

// =============================================================================================
// Setup, open, close
// =============================================================================================

void UTerminalSession::Setup(ATerminalActor* InTerminal, UTerminalDefinition* InDefinition)
{
	Terminal = InTerminal;
	Definition = InDefinition;

	if (UTerminalSubsystem* Subsystem = GetTerminalSubsystem())
	{
		const FName Saved = Subsystem->GetSessionAccount(FName(*GetTerminalIdString()));
		if (Definition && !Saved.IsNone() && Definition->FindAccount(Saved))
		{
			AccountId = Saved;
		}
	}

	if (bPowered)
	{
		StartBoot();
	}
	else
	{
		SetMode(ETerminalMode::Off);
	}
}

void UTerminalSession::Open(AActor* InUser)
{
	User = InUser;
	PlayerDevice::OnChanged().Remove(DeviceHandle);
	DeviceHandle = PlayerDevice::OnChanged().AddUObject(this, &UTerminalSession::HandleDeviceChanged);
	if (Mode == ETerminalMode::Off)
	{
		RebuildScreen(false);
		return;
	}
	if (Mode == ETerminalMode::Booting)
	{
		return; // badge read once booted
	}
	if (Mode == ETerminalMode::Menu)
	{
		TryBadgeLogin();
	}
	RebuildScreen(false);
}

void UTerminalSession::HandleDeviceChanged()
{
	if (User.IsValid())
	{
		RebuildScreen(false);
		RevealedChars = (float)Screen.CountBodyChars();
	}
}

void UTerminalSession::Close()
{
	PlayerDevice::OnChanged().Remove(DeviceHandle);
	DeviceHandle.Reset();
	StopCamera();
	if (Mode == ETerminalMode::Prompt || Mode == ETerminalMode::Confirm || Mode == ETerminalMode::Step
		|| Mode == ETerminalMode::Message || Mode == ETerminalMode::Camera || Mode == ETerminalMode::Document)
	{
		ActiveStep = nullptr;
		Typed.Reset();
		OnPromptGranted = nullptr;
		OnConfirmed = nullptr;
		OnMessageDone = nullptr;
		if (Definition && Definition->bRequireLogin && AccountId.IsNone())
		{
			User.Reset();
			StartLogin();
			return;
		}
		User.Reset();
		ReturnToMenu();
		return;
	}
	User.Reset();
}

FGameplayTagContainer UTerminalSession::GetRights() const
{
	FGameplayTagContainer Rights;
	if (Definition)
	{
		Rights.AppendTags(Definition->GuestRights);
		if (const FTerminalAccount* Account = Definition->FindAccount(AccountId))
		{
			Rights.AppendTags(Account->Rights);
		}
	}
	return Rights;
}

const FTerminalTheme& UTerminalSession::GetTheme() const
{
	return Definition ? Definition->GetTheme() : UTerminalSettings::Get()->DefaultTheme;
}

int32 UTerminalSession::GetColumns() const
{
	return FMath::Max(20, GetTheme().Columns);
}

int32 UTerminalSession::GetBodyRows() const
{
	return FMath::Max(4, GetTheme().Rows - 2);
}

UTerminalSubsystem* UTerminalSession::GetTerminalSubsystem() const
{
	return Terminal.IsValid() ? UTerminalSubsystem::Get(Terminal.Get()) : nullptr;
}

FString UTerminalSession::GetTerminalIdString() const
{
	return Terminal.IsValid() ? Terminal->GetTerminalId().ToString() : FString(TEXT("Terminal"));
}

// =============================================================================================
// Text helpers
// =============================================================================================

FString UTerminalSession::Display(const FText& Text) const
{
	return Display(Text.ToString());
}

FString UTerminalSession::Display(const FString& Text) const
{
	return GetTheme().bUppercase ? Text.ToUpper() : Text;
}

TArray<FString> UTerminalSession::Wrap(const FString& Text, int32 Indent) const
{
	TArray<FString> Out;
	const int32 Width = FMath::Max(8, GetColumns() - Indent);
	const FString Pad = FString::ChrN(Indent, TEXT(' '));

	TArray<FString> Paragraphs;
	Text.Replace(TEXT("\r"), TEXT("")).ParseIntoArray(Paragraphs, TEXT("\n"), false);
	for (const FString& Paragraph : Paragraphs)
	{
		if (Paragraph.IsEmpty())
		{
			Out.Add(FString());
			continue;
		}
		FString Line;
		TArray<FString> Words;
		Paragraph.ParseIntoArray(Words, TEXT(" "), false);
		for (FString Word : Words)
		{
			// A word longer than the line is cut.
			while (Word.Len() > Width)
			{
				if (!Line.IsEmpty())
				{
					Out.Add(Pad + Line);
					Line.Reset();
				}
				Out.Add(Pad + Word.Left(Width));
				Word.RightChopInline(Width);
			}
			if (Line.IsEmpty())
			{
				Line = Word;
			}
			else if (Line.Len() + 1 + Word.Len() <= Width)
			{
				Line += TEXT(" ") + Word;
			}
			else
			{
				Out.Add(Pad + Line);
				Line = Word;
			}
		}
		Out.Add(Pad + Line);
	}
	return Out;
}

FString UTerminalSession::PadWithStatus(const FString& Left, const FString& Right) const
{
	if (Right.IsEmpty())
	{
		return Left;
	}
	const int32 Room = GetColumns() - Right.Len() - 1;
	if (Left.Len() + 2 >= Room)
	{
		return Left.Left(FMath::Max(0, Room - 2)) + TEXT(" ");
	}
	return Left + TEXT(" ") + FString::ChrN(Room - Left.Len() - 1, TEXT('.'));
}

void UTerminalSession::AddWrapped(FTerminalScreen& Out, const FString& Text, ETerminalLineStyle Style, int32 Indent) const
{
	for (const FString& Line : Wrap(Text, Indent))
	{
		Out.Lines.Add(FTerminalLine(Line, Style));
	}
}

FString UTerminalSession::GetHeaderRight() const
{
	if (Definition)
	{
		if (const FTerminalAccount* Account = Definition->FindAccount(AccountId))
		{
			return Display(FText::Format(Txt(TEXT("Terminals.User"), LOCTEXT("User", "USER: {0}")), Account->GetDisplayName()));
		}
	}
	return Display(Txt(TEXT("Terminals.Guest"), LOCTEXT("Guest", "GUEST")));
}

void UTerminalSession::Publish(const FGameplayTag& EventTag, FName Name, const FGameplayTagContainer& Tags, float Magnitude) const
{
	ATerminalActor* Owner = Terminal.Get();
	UGameplayEventBus* Bus = Owner ? UGameplayEventBus::Get(Owner) : nullptr;
	if (!Bus || !EventTag.IsValid())
	{
		return;
	}
	Bus->PublishEventWithDetails(EventTag, Owner, Tags, Magnitude, Name, User.Get());
}

// =============================================================================================
// Modes
// =============================================================================================

void UTerminalSession::SetMode(ETerminalMode NewMode, bool bAnimateText)
{
	if (Mode != ETerminalMode::Camera && NewMode == ETerminalMode::Camera)
	{
		// started by OpenCamera
	}
	else if (Mode == ETerminalMode::Camera && NewMode != ETerminalMode::Camera)
	{
		StopCamera();
	}
	Mode = NewMode;
	ModeTime = 0.f;
	RebuildScreen(bAnimateText);
}

void UTerminalSession::StartBoot()
{
	bBooted = false;
	BootLines.Reset();
	if (Definition)
	{
		for (const FText& Line : Definition->BootLines)
		{
			BootLines.Append(Wrap(Display(Line)));
		}
	}
	OnSound.Broadcast(ETerminalSound::Boot);
	if (BootLines.Num() == 0)
	{
		FinishBoot();
		return;
	}
	SetMode(ETerminalMode::Booting);
}

void UTerminalSession::FinishBoot()
{
	bBooted = true;
	if (!Definition)
	{
		PageStack.Reset();
		SetMode(ETerminalMode::Menu);
		return;
	}
	if (Definition->bRequireLogin && AccountId.IsNone())
	{
		TryBadgeLogin();
		if (AccountId.IsNone() && Mode != ETerminalMode::Busy)
		{
			StartLogin();
		}
		return;
	}
	GoToStart();
	TryBadgeLogin();
}

void UTerminalSession::GoToStart()
{
	PageStack.Reset();
	FName Start = Definition ? Definition->GetStartPageId() : NAME_None;
	if (Definition)
	{
		if (const FTerminalAccount* Account = Definition->FindAccount(AccountId))
		{
			if (!Account->HomePage.IsNone() && Definition->FindPage(Account->HomePage))
			{
				Start = Account->HomePage;
			}
		}
	}
	if (!Start.IsNone())
	{
		PageStack.Add(Start);
	}
	SetMode(ETerminalMode::Menu);
}

void UTerminalSession::ReturnToMenu()
{
	if (PageStack.Num() == 0 && Definition)
	{
		GoToStart();
		return;
	}
	SetMode(ETerminalMode::Menu, false);
}

void UTerminalSession::ShowMessage(const TArray<FString>& InLines, ETerminalLineStyle Style, TFunction<void()> OnDone)
{
	MessageLines = InLines;
	MessageStyle = Style;
	OnMessageDone = MoveTemp(OnDone);
	SetMode(ETerminalMode::Message);
}

void UTerminalSession::StartBusy(const FString& Text, float Seconds, TFunction<void()> OnDone)
{
	BusyText = Text;
	BusyRemaining = FMath::Max(0.f, Seconds);
	OnBusyDone = MoveTemp(OnDone);
	SetMode(ETerminalMode::Busy);
}

// =============================================================================================
// Power and signal
// =============================================================================================

void UTerminalSession::SetPowered(bool bInPowered)
{
	if (bPowered == bInPowered)
	{
		return;
	}
	bPowered = bInPowered;
	if (!bPowered)
	{
		StopCamera();
		ActiveStep = nullptr;
		Typed.Reset();
		OnPromptGranted = nullptr;
		OnConfirmed = nullptr;
		OnMessageDone = nullptr;
		OnBusyDone = nullptr;
		SetMode(ETerminalMode::Off);
		return;
	}
	StartBoot();
}

void UTerminalSession::SetSignalQuality(float InQuality)
{
	SignalQuality = FMath::Clamp(InQuality, 0.f, 1.f);
}

void UTerminalSession::LoseSignal()
{
	StopCamera();
	ActiveStep = nullptr;
	Typed.Reset();
	OnPromptGranted = nullptr;
	OnConfirmed = nullptr;
	OnMessageDone = nullptr;
	OnBusyDone = nullptr;
	SignalLostRemaining = SignalLostSeconds;
	OnSound.Broadcast(ETerminalSound::Deny);
	SetMode(ETerminalMode::SignalLost);
}

// =============================================================================================
// Tick
// =============================================================================================

void UTerminalSession::Tick(float DeltaSeconds)
{
	ModeTime += DeltaSeconds;

	// Tube on / off.
	const float Target = (bPowered && Mode != ETerminalMode::Off) ? 1.f : 0.f;
	const float Speed = Target > PowerLevel ? 1.f / PowerOnSeconds : 1.f / PowerOffSeconds;
	PowerLevel = FMath::FInterpConstantTo(PowerLevel, Target, DeltaSeconds, Speed);

	// Typed-out text.
	const float CharsPerSecond = GetTheme().CharsPerSecond;
	const int32 Total = Screen.CountBodyChars();
	if (CharsPerSecond <= 0.f)
	{
		RevealedChars = (float)Total;
	}
	else if (RevealedChars < Total)
	{
		RevealedChars = FMath::Min((float)Total, RevealedChars + CharsPerSecond * DeltaSeconds);
	}

	// Interference.
	const float Threshold = UTerminalSettings::Get()->SignalLossThreshold;
	if (bPowered && Mode != ETerminalMode::Off && Mode != ETerminalMode::SignalLost && Mode != ETerminalMode::Booting
		&& SignalQuality < Threshold && Threshold > 0.f)
	{
		const float ChancePerSecond = SignalQuality <= DeadSignal ? 100.f : 0.6f * (Threshold - SignalQuality) / Threshold;
		if (FMath::FRand() < ChancePerSecond * DeltaSeconds)
		{
			LoseSignal();
			return;
		}
	}

	switch (Mode)
	{
	case ETerminalMode::Booting:
		if (RevealedChars >= Total && ModeTime > (Total / FMath::Max(1.f, CharsPerSecond)) + BootHold)
		{
			FinishBoot();
		}
		break;

	case ETerminalMode::Busy:
		BusyRemaining -= DeltaSeconds;
		if (BusyRemaining <= 0.f)
		{
			TFunction<void()> Done = MoveTemp(OnBusyDone);
			OnBusyDone = nullptr;
			if (Done)
			{
				Done();
			}
			else
			{
				ReturnToMenu();
			}
		}
		else
		{
			RebuildScreen(false); // animated dots
		}
		break;

	case ETerminalMode::Step:
		if (ActiveStep)
		{
			const ETerminalStepState State = ActiveStep->Tick(this, DeltaSeconds);
			if (State == ETerminalStepState::Succeeded)
			{
				ActiveStep = nullptr;
				DoEntryAction();
			}
			else if (State == ETerminalStepState::Failed)
			{
				ActiveStep = nullptr;
				ReturnToMenu();
			}
			else
			{
				RebuildScreen(false);
			}
		}
		else
		{
			ReturnToMenu();
		}
		break;

	case ETerminalMode::SignalLost:
		SignalLostRemaining -= DeltaSeconds;
		if (SignalLostRemaining <= 0.f && SignalQuality > DeadSignal)
		{
			if (Definition && Definition->bRequireLogin && AccountId.IsNone())
			{
				StartLogin();
			}
			else
			{
				ReturnToMenu();
			}
		}
		break;

	case ETerminalMode::Menu:
	case ETerminalMode::Camera:
		StatusTimer -= DeltaSeconds;
		if (StatusTimer <= 0.f)
		{
			StatusTimer = StatusInterval;
			RebuildScreen(false);
		}
		break;

	default:
		break;
	}
}

// =============================================================================================
// Keys
// =============================================================================================

void UTerminalSession::HandleKey(ETerminalKey Key, const FString& Char)
{
	if (Key == ETerminalKey::None || !bPowered || Mode == ETerminalMode::Off)
	{
		return;
	}

	// First press while text is being typed out: show it all.
	const int32 Total = Screen.CountBodyChars();
	const bool bWasRevealing = RevealedChars < Total;
	RevealedChars = (float)Total;

	OnSound.Broadcast(ETerminalSound::Key);

	switch (Mode)
	{
	case ETerminalMode::Booting:
		if (Key == ETerminalKey::Cancel)
		{
			OnExitRequested.Broadcast();
			return;
		}
		if (!bWasRevealing)
		{
			FinishBoot();
		}
		return;

	case ETerminalMode::Menu:
	{
		const TArray<FVisibleEntry> Entries = GetVisibleEntries();
		const FName PageId = GetCurrentPageId();
		int32& Selected = SelectionByPage.FindOrAdd(PageId);
		Selected = Entries.Num() > 0 ? FMath::Clamp(Selected, 0, Entries.Num() - 1) : 0;
		switch (Key)
		{
		case ETerminalKey::Up:
			if (Entries.Num() > 0) { Selected = (Selected + Entries.Num() - 1) % Entries.Num(); }
			RebuildScreen(false);
			return;
		case ETerminalKey::Down:
			if (Entries.Num() > 0) { Selected = (Selected + 1) % Entries.Num(); }
			RebuildScreen(false);
			return;
		case ETerminalKey::PageUp:
			Selected = 0;
			RebuildScreen(false);
			return;
		case ETerminalKey::PageDown:
			Selected = FMath::Max(0, Entries.Num() - 1);
			RebuildScreen(false);
			return;
		case ETerminalKey::Enter:
		case ETerminalKey::Right:
			ActivateSelected();
			return;
		case ETerminalKey::Erase:
		case ETerminalKey::Cancel:
		case ETerminalKey::Left:
			GoBack();
			return;
		case ETerminalKey::Char:
			if (Char.Len() == 1 && FChar::IsDigit(Char[0]) && Char[0] != TEXT('0'))
			{
				const int32 Index = Char[0] - TEXT('1');
				if (Entries.IsValidIndex(Index))
				{
					Selected = Index;
					ActivateSelected();
				}
			}
			return;
		default:
			return;
		}
	}

	case ETerminalMode::Document:
	{
		const int32 Step = FMath::Max(1, GetBodyRows() - 6);
		switch (Key)
		{
		case ETerminalKey::Up: DocumentScroll = FMath::Max(0, DocumentScroll - 1); RebuildScreen(false); return;
		case ETerminalKey::Down: DocumentScroll += 1; RebuildScreen(false); return;
		case ETerminalKey::PageUp: DocumentScroll = FMath::Max(0, DocumentScroll - Step); RebuildScreen(false); return;
		case ETerminalKey::PageDown: DocumentScroll += Step; RebuildScreen(false); return;
		case ETerminalKey::Erase:
		case ETerminalKey::Cancel:
		case ETerminalKey::Left:
		case ETerminalKey::Enter:
			OpenDocumentId = NAME_None;
			ReturnToMenu();
			return;
		default:
			return;
		}
	}

	case ETerminalMode::Prompt:
	{
		ETerminalKey PickedKey = Key;
		FString PickedChar;
		if (PickLetter(Key, PickedKey, PickedChar))
		{
			if (PickedKey == ETerminalKey::None)
			{
				RebuildScreen(false);
				RevealedChars = (float)Screen.CountBodyChars();
			}
			else
			{
				TypeInPrompt(PickedKey, PickedChar);
			}
			return;
		}
		TypeInPrompt(Key, Char);
		return;
	}

	case ETerminalMode::Confirm:
	{
		const bool bYes = Key == ETerminalKey::Enter
			|| (Key == ETerminalKey::Char && (Char.Equals(TEXT("Y"), ESearchCase::IgnoreCase) || Char.Equals(TEXT("O"), ESearchCase::IgnoreCase)));
		const bool bNo = Key == ETerminalKey::Cancel || Key == ETerminalKey::Erase
			|| (Key == ETerminalKey::Char && Char.Equals(TEXT("N"), ESearchCase::IgnoreCase));
		if (bYes)
		{
			TFunction<void()> Then = MoveTemp(OnConfirmed);
			OnConfirmed = nullptr;
			if (Then) { Then(); } else { ReturnToMenu(); }
		}
		else if (bNo)
		{
			OnConfirmed = nullptr;
			ReturnToMenu();
		}
		return;
	}

	case ETerminalMode::Message:
		if (!bWasRevealing || Key == ETerminalKey::Enter || Key == ETerminalKey::Cancel)
		{
			TFunction<void()> Done = MoveTemp(OnMessageDone);
			OnMessageDone = nullptr;
			if (Done) { Done(); } else { ReturnToMenu(); }
		}
		return;

	case ETerminalMode::Camera:
	{
		const TArray<FName> Links = GetCameraLinks();
		const int32 Current = Links.IndexOfByKey(CameraLink);
		if ((Key == ETerminalKey::Right || Key == ETerminalKey::Down) && Links.Num() > 1)
		{
			OpenCamera(Links[(Current + 1) % Links.Num()]);
		}
		else if ((Key == ETerminalKey::Left || Key == ETerminalKey::Up) && Links.Num() > 1)
		{
			OpenCamera(Links[(Current + Links.Num() - 1) % Links.Num()]);
		}
		else if (Key == ETerminalKey::Cancel || Key == ETerminalKey::Erase || Key == ETerminalKey::Enter)
		{
			ReturnToMenu();
		}
		return;
	}

	case ETerminalMode::Step:
		if (ActiveStep)
		{
			if (Key == ETerminalKey::Cancel)
			{
				ActiveStep = nullptr;
				ReturnToMenu();
				return;
			}
			const ETerminalStepState State = ActiveStep->HandleKey(this, Key, Char);
			if (State == ETerminalStepState::Succeeded)
			{
				ActiveStep = nullptr;
				DoEntryAction();
			}
			else if (State == ETerminalStepState::Failed)
			{
				ActiveStep = nullptr;
				ReturnToMenu();
			}
			else
			{
				RebuildScreen(false);
			}
		}
		return;

	case ETerminalMode::Busy:
	case ETerminalMode::SignalLost:
		if (Key == ETerminalKey::Cancel && Mode == ETerminalMode::SignalLost)
		{
			OnExitRequested.Broadcast();
		}
		return;

	default:
		return;
	}
}

void UTerminalSession::TypeInPrompt(ETerminalKey Key, const FString& Char)
{
	switch (Key)
	{
	case ETerminalKey::Char:
		if (Typed.Len() < 32)
		{
			Typed += Char;
			PromptError.Reset();
		}
		RebuildScreen(false);
		RevealedChars = (float)Screen.CountBodyChars();
		return;
	case ETerminalKey::Erase:
		if (Typed.Len() > 0)
		{
			Typed.LeftChopInline(1);
			RebuildScreen(false);
			RevealedChars = (float)Screen.CountBodyChars();
			return;
		}
		// fall through: Backspace on an empty prompt cancels
	case ETerminalKey::Cancel:
	{
		Typed.Reset();
		OnPromptGranted = nullptr;
		const bool bLoginWall = Definition && Definition->bRequireLogin && AccountId.IsNone();
		if (bLoginWall)
		{
			OnExitRequested.Broadcast();
			StartLogin();
		}
		else
		{
			ReturnToMenu();
		}
		return;
	}
	case ETerminalKey::Complete:
		if (UTerminalSettings::Get()->bOfferKnownCodes && PromptKind != EPromptKind::UserName
			&& PromptLock.CodeKnowledge.IsValid() && GetTerminalSubsystem() && GetTerminalSubsystem()->Knows(PromptLock.CodeKnowledge))
		{
			Typed = PromptLock.Code;
			RebuildScreen(false);
			RevealedChars = (float)Screen.CountBodyChars();
		}
		return;
	case ETerminalKey::Enter:
		SubmitPrompt();
		return;
	default:
		return;
	}
}

bool UTerminalSession::PickLetter(ETerminalKey Key, ETerminalKey& OutKey, FString& OutChar)
{
	if (!PlayerDevice::IsUsingGamepad())
	{
		return false;
	}
	if (!Letters)
	{
		Letters = MakeShared<FTerminalLetterGrid>();
	}
	OutKey = ETerminalKey::None;
	switch (Key)
	{
	case ETerminalKey::Up: Letters->Move(0, -1); return true;
	case ETerminalKey::Down: Letters->Move(0, 1); return true;
	case ETerminalKey::Left: Letters->Move(-1, 0); return true;
	case ETerminalKey::Right: Letters->Move(1, 0); return true;
	case ETerminalKey::Enter:
		switch (Letters->GetCell())
		{
		case FTerminalLetterGrid::ECell::Erase: OutKey = Typed.IsEmpty() ? ETerminalKey::None : ETerminalKey::Erase; break;
		case FTerminalLetterGrid::ECell::Validate: OutKey = ETerminalKey::Enter; break;
		default: OutKey = ETerminalKey::Char; OutChar = Letters->GetCharacter(); break;
		}
		return true;
	default:
		return false;
	}
}

// =============================================================================================
// Pages and entries
// =============================================================================================

const FTerminalPage* UTerminalSession::GetCurrentPage() const
{
	return Definition && PageStack.Num() > 0 ? Definition->FindPage(PageStack.Last()) : nullptr;
}

TArray<UTerminalSession::FVisibleEntry> UTerminalSession::GetVisibleEntries() const
{
	TArray<FVisibleEntry> Out;
	const FTerminalPage* Page = GetCurrentPage();
	if (!Page)
	{
		return Out;
	}
	const UTerminalSubsystem* Subsystem = GetTerminalSubsystem();
	for (int32 i = 0; i < Page->Entries.Num(); ++i)
	{
		const FTerminalEntry& Entry = Page->Entries[i];
		if (Entry.RevealedByKnowledge.IsValid() && !(Subsystem && Subsystem->Knows(Entry.RevealedByKnowledge)))
		{
			continue;
		}
		if (Entry.Kind == ETerminalEntryKind::Login && !AccountId.IsNone())
		{
			continue;
		}
		if (Entry.Kind == ETerminalEntryKind::Logout && AccountId.IsNone())
		{
			continue;
		}
		if (Entry.Kind == ETerminalEntryKind::List)
		{
			// The lock of the List line protects every line it gives.
			TArray<FTerminalEntry> Lines;
			if (Subsystem && IsLockOpen(Entry.Lock, MakeLockKey(Entry.Lock, FString::Printf(TEXT("%s.e%d"), *GetCurrentPageId().ToString(), i))))
			{
				Lines = Subsystem->GetListEntries(MakeCommandContext(Entry.Command));
			}
			for (const FTerminalEntry& Line : Lines)
			{
				if (Line.Kind != ETerminalEntryKind::List)
				{
					FVisibleEntry& Dynamic = Out.AddDefaulted_GetRef();
					Dynamic.Index = i;
					Dynamic.Entry = Line;
				}
			}
			if (Lines.Num() > 0 || Entry.Label.IsEmpty())
			{
				continue;
			}
		}
		FVisibleEntry Visible;
		Visible.Index = i;
		Visible.Entry = Entry;
		Out.Add(Visible);
	}
	if (Page->bAddBackEntry && PageStack.Num() > 1)
	{
		FVisibleEntry Back;
		Back.Entry.Kind = ETerminalEntryKind::Back;
		Back.Entry.Label = Txt(TEXT("Terminals.Back"), LOCTEXT("Back", "Back"));
		Out.Add(Back);
	}
	return Out;
}

FName UTerminalSession::MakeLockKey(const FTerminalLock& Lock, const FString& Suffix) const
{
	if (!Lock.LockId.IsNone())
	{
		return Lock.LockId;
	}
	return FName(*FString::Printf(TEXT("%s.%s"), *GetTerminalIdString(), *Suffix));
}

FName UTerminalSession::MakeDocumentKey(FName DocumentId) const
{
	return FName(*FString::Printf(TEXT("%s.%s"), Definition ? *Definition->GetName() : TEXT("None"), *DocumentId.ToString()));
}

bool UTerminalSession::IsLockOpen(const FTerminalLock& Lock, FName LockKey) const
{
	if (!Lock.IsProtected())
	{
		return true;
	}
	if (!Lock.RequiredRights.IsEmpty() && GetRights().HasAll(Lock.RequiredRights))
	{
		return true;
	}
	const UTerminalSubsystem* Subsystem = GetTerminalSubsystem();
	return Lock.HasCode() && Subsystem && Subsystem->IsLockOpen(LockKey);
}

bool UTerminalSession::IsEntryOpen(const FTerminalEntry& Entry, FName LockKey) const
{
	if (!IsLockOpen(Entry.Lock, LockKey))
	{
		return false;
	}
	if (!Definition)
	{
		return true;
	}
	if (Entry.Kind == ETerminalEntryKind::Page)
	{
		if (const FTerminalPage* Page = Definition->FindPage(Entry.Target))
		{
			return IsLockOpen(Page->Lock, MakeLockKey(Page->Lock, TEXT("page.") + Entry.Target.ToString()));
		}
	}
	if (Entry.Kind == ETerminalEntryKind::Document)
	{
		if (const FTerminalDocument* Doc = Definition->FindDocument(Entry.Target))
		{
			return IsLockOpen(Doc->Lock, MakeLockKey(Doc->Lock, TEXT("doc.") + Entry.Target.ToString()));
		}
	}
	return true;
}

void UTerminalSession::GoBack()
{
	if (PageStack.Num() > 1)
	{
		PageStack.Pop();
		SetMode(ETerminalMode::Menu);
		return;
	}
	OnExitRequested.Broadcast();
}

void UTerminalSession::OpenPage(FName PageId, bool bPush)
{
	if (!Definition)
	{
		return;
	}
	const FTerminalPage* Page = Definition->FindPage(PageId);
	if (!Page)
	{
		UE_LOG(LogTerminals, Warning, TEXT("[Terminals] %s: page '%s' does not exist."), *GetTerminalIdString(), *PageId.ToString());
		return;
	}
	const FTerminalLock Lock = Page->Lock;
	const FString What = Display(Page->Title);
	RequestAccess(Lock, MakeLockKey(Lock, TEXT("page.") + PageId.ToString()), What, [this, PageId, bPush]()
	{
		if (bPush)
		{
			PageStack.Add(PageId);
		}
		SelectionByPage.FindOrAdd(PageId) = 0;
		SetMode(ETerminalMode::Menu);
	});
}

void UTerminalSession::ActivateSelected()
{
	ActivateEntryAt(SelectionByPage.FindRef(GetCurrentPageId()));
}

void UTerminalSession::ActivateEntryAt(int32 VisibleIndex)
{
	const TArray<FVisibleEntry> Entries = GetVisibleEntries();
	if (!Entries.IsValidIndex(VisibleIndex))
	{
		return;
	}
	const FVisibleEntry& Visible = Entries[VisibleIndex];
	const FName LockKey = MakeLockKey(Visible.Entry.Lock, FString::Printf(TEXT("%s.e%d"), *GetCurrentPageId().ToString(), Visible.Index));
	ActivateEntry(Visible.Entry, LockKey);
}

void UTerminalSession::ActivateEntry(const FTerminalEntry& Entry, FName LockKey)
{
	PendingEntry = Entry;
	RequestAccess(Entry.Lock, LockKey, Display(Entry.Label), [this]() { RunEntryStep(); });
}

void UTerminalSession::RunEntryStep()
{
	if (PendingEntry.Step)
	{
		ActiveStep = DuplicateObject<UTerminalStep>(PendingEntry.Step, this);
		SetMode(ETerminalMode::Step);
		ActiveStep->Begin(this);
		RebuildScreen(true);
		return;
	}
	DoEntryAction();
}

void UTerminalSession::DoEntryAction()
{
	const FTerminalEntry Entry = PendingEntry;
	switch (Entry.Kind)
	{
	case ETerminalEntryKind::Page:
		OpenPage(Entry.Target);
		break;
	case ETerminalEntryKind::Document:
		OpenDocument(Entry.Target);
		break;
	case ETerminalEntryKind::Command:
		if (!Entry.Confirm.IsEmpty())
		{
			ConfirmQuestion = Display(Entry.Confirm);
			const FTerminalCommand Command = Entry.Command;
			OnConfirmed = [this, Command]() { RunCommand(Command); };
			SetMode(ETerminalMode::Confirm);
		}
		else
		{
			RunCommand(Entry.Command);
		}
		break;
	case ETerminalEntryKind::Camera:
		OpenCamera(Entry.Target);
		break;
	case ETerminalEntryKind::Login:
		StartLogin();
		break;
	case ETerminalEntryKind::Logout:
		Logout();
		break;
	case ETerminalEntryKind::Back:
		GoBack();
		break;
	case ETerminalEntryKind::Exit:
		OnExitRequested.Broadcast();
		break;
	case ETerminalEntryKind::List:
		ReturnToMenu(); // the "nothing here" line
		break;
	}
}

// =============================================================================================
// Access
// =============================================================================================

void UTerminalSession::RequestAccess(const FTerminalLock& Lock, FName LockKey, const FString& What, TFunction<void()> OnGranted)
{
	if (IsLockOpen(Lock, LockKey))
	{
		OnGranted();
		return;
	}

	UTerminalSubsystem* Subsystem = GetTerminalSubsystem();
	if (!Lock.HasCode())
	{
		// Rights only: nothing to type.
		OnSound.Broadcast(ETerminalSound::Deny);
		Publish(TerminalTags::Event_Terminal_AccessDenied, LockKey, Lock.RequiredRights, 0.f);
		TArray<FString> Lines;
		Lines.Add(Display(Txt(TEXT("Terminals.Denied"), LOCTEXT("Denied", "ACCESS DENIED"))));
		Lines.Add(FString());
		Lines.Append(Wrap(Display(Txt(TEXT("Terminals.NoClearance"), LOCTEXT("NoClearance", "Insufficient clearance. Log in with an authorised account or badge.")))));
		ShowMessage(Lines, ETerminalLineStyle::Alert);
		return;
	}

	const double LockoutEnd = Subsystem ? Subsystem->GetLockoutEnd(LockKey) : 0.0;
	const double Now = FPlatformTime::Seconds();
	if (LockoutEnd > Now)
	{
		OnSound.Broadcast(ETerminalSound::Deny);
		TArray<FString> Lines;
		Lines.Append(Wrap(Display(FText::Format(Txt(TEXT("Terminals.LockedOut"), LOCTEXT("LockedOut", "TERMINAL LOCKED. RETRY IN {0} S.")),
			FText::AsNumber(FMath::CeilToInt(LockoutEnd - Now))))));
		ShowMessage(Lines, ETerminalLineStyle::Alert);
		return;
	}

	PromptKind = EPromptKind::Code;
	PromptLock = Lock;
	PromptLockKey = LockKey;
	PromptTitle = What;
	PromptError.Reset();
	Typed.Reset();
	OnPromptGranted = MoveTemp(OnGranted);
	SetMode(ETerminalMode::Prompt);
}

void UTerminalSession::SubmitPrompt()
{
	UTerminalSubsystem* Subsystem = GetTerminalSubsystem();

	if (PromptKind == EPromptKind::UserName)
	{
		const FTerminalAccount* Account = Definition ? Definition->FindAccountByName(Typed) : nullptr;
		PendingAccount = Account ? Account->Id : NAME_None;
		bPendingAccountExists = Account != nullptr;
		if (Account && !Account->Password.HasCode())
		{
			LoginAs(Account->Id, false);
			return;
		}
		// Always ask the password, even for an unknown user: the terminal does not tell which one was wrong.
		PromptKind = EPromptKind::Password;
		PromptTitle = Display(Typed);
		PromptLock = Account ? Account->Password : FTerminalLock();
		PromptLock.RequiredRights.Reset();
		PromptLockKey = FName(*(GetTerminalIdString() + TEXT(".login")));
		if (!Account)
		{
			PromptLock.Code = FString();
		}
		Typed.Reset();
		PromptError.Reset();
		SetMode(ETerminalMode::Prompt, false);
		return;
	}

	const bool bGood = PromptLock.HasCode() && Normalize(Typed) == Normalize(PromptLock.Code)
		&& (PromptKind != EPromptKind::Password || bPendingAccountExists);
	Typed.Reset();

	if (bGood)
	{
		if (Subsystem)
		{
			Subsystem->ClearFailedAttempts(PromptLockKey);
		}
		OnSound.Broadcast(ETerminalSound::Accept);
		if (PromptKind == EPromptKind::Password)
		{
			LoginAs(PendingAccount, false);
			return;
		}
		if (Subsystem)
		{
			Subsystem->MarkLockOpen(PromptLockKey);
		}
		Publish(TerminalTags::Event_Terminal_Unlocked, PromptLockKey);
		TFunction<void()> Granted = MoveTemp(OnPromptGranted);
		OnPromptGranted = nullptr;
		StartBusy(Display(Txt(TEXT("Terminals.Granted"), LOCTEXT("Granted", "ACCESS GRANTED"))), ShortPause, MoveTemp(Granted));
		return;
	}

	// Wrong.
	const int32 Failed = Subsystem ? Subsystem->AddFailedAttempt(PromptLockKey) : 1;
	OnSound.Broadcast(ETerminalSound::Deny);
	Publish(TerminalTags::Event_Terminal_AccessDenied, PromptLockKey, FGameplayTagContainer(), (float)Failed);

	if (PromptLock.MaxAttempts > 0 && Failed >= PromptLock.MaxAttempts)
	{
		if (Subsystem)
		{
			Subsystem->ClearFailedAttempts(PromptLockKey);
			Subsystem->SetLockoutEnd(PromptLockKey, FPlatformTime::Seconds() + PromptLock.LockoutSeconds);
		}
		OnPromptGranted = nullptr;
		OnSound.Broadcast(ETerminalSound::Alarm);
		Publish(TerminalTags::Event_Terminal_Alarm, PromptLockKey, FGameplayTagContainer(), (float)Failed);
		TArray<FString> Lines;
		Lines.Add(Display(Txt(TEXT("Terminals.Denied"), LOCTEXT("Denied", "ACCESS DENIED"))));
		Lines.Add(FString());
		Lines.Append(Wrap(Display(FText::Format(Txt(TEXT("Terminals.LockedOut"), LOCTEXT("LockedOut", "TERMINAL LOCKED. RETRY IN {0} S.")),
			FText::AsNumber(FMath::CeilToInt(PromptLock.LockoutSeconds))))));
		const bool bLoginWall = PromptKind == EPromptKind::Password && Definition && Definition->bRequireLogin && AccountId.IsNone();
		ShowMessage(Lines, ETerminalLineStyle::Alert, [this, bLoginWall]()
		{
			if (bLoginWall) { StartLogin(); } else { ReturnToMenu(); }
		});
		return;
	}

	if (PromptKind == EPromptKind::Password)
	{
		// Back to the user name.
		PromptError = Display(Txt(TEXT("Terminals.LoginIncorrect"), LOCTEXT("LoginIncorrect", "LOGIN INCORRECT")));
		PromptKind = EPromptKind::UserName;
		PromptTitle.Reset();
		PromptLock = FTerminalLock();
		SetMode(ETerminalMode::Prompt, false);
		return;
	}

	FString Error = Display(Txt(TEXT("Terminals.Denied"), LOCTEXT("Denied", "ACCESS DENIED")));
	if (PromptLock.MaxAttempts > 0)
	{
		Error += TEXT(" - ") + Display(FText::Format(Txt(TEXT("Terminals.AttemptsLeft"), LOCTEXT("AttemptsLeft", "{0} attempt(s) left")),
			FText::AsNumber(PromptLock.MaxAttempts - Failed)));
	}
	PromptError = Error;
	SetMode(ETerminalMode::Prompt, false);
}

// =============================================================================================
// Login
// =============================================================================================

void UTerminalSession::StartLogin()
{
	PromptKind = EPromptKind::UserName;
	PromptTitle.Reset();
	PromptError.Reset();
	PromptLock = FTerminalLock();
	PromptLockKey = NAME_None;
	Typed.Reset();
	OnPromptGranted = nullptr;
	SetMode(ETerminalMode::Prompt);
}

void UTerminalSession::LoginAs(FName InAccountId, bool bByBadge)
{
	const FTerminalAccount* Account = Definition ? Definition->FindAccount(InAccountId) : nullptr;
	if (!Account)
	{
		return;
	}
	AccountId = InAccountId;
	if (UTerminalSubsystem* Subsystem = GetTerminalSubsystem())
	{
		Subsystem->SetSessionAccount(FName(*GetTerminalIdString()), AccountId);
	}
	OnSound.Broadcast(ETerminalSound::Accept);
	Publish(TerminalTags::Event_Terminal_LoggedIn, AccountId, Account->Rights, bByBadge ? 1.f : 0.f);

	const FText Line = bByBadge
		? FText::Format(Txt(TEXT("Terminals.Badge"), LOCTEXT("Badge", "BADGE READ: {0}")), Account->GetDisplayName())
		: FText::Format(Txt(TEXT("Terminals.Welcome"), LOCTEXT("Welcome", "WELCOME, {0}")), Account->GetDisplayName());
	StartBusy(Display(Line), ShortPause * 1.5f, [this]() { GoToStart(); });
}

void UTerminalSession::Logout()
{
	AccountId = NAME_None;
	if (UTerminalSubsystem* Subsystem = GetTerminalSubsystem())
	{
		Subsystem->SetSessionAccount(FName(*GetTerminalIdString()), NAME_None);
	}
	StartBusy(Display(Txt(TEXT("Terminals.LoggedOut"), LOCTEXT("LoggedOut", "SESSION CLOSED."))), ShortPause, [this]()
	{
		if (Definition && Definition->bRequireLogin) { StartLogin(); } else { GoToStart(); }
	});
}

void UTerminalSession::TryBadgeLogin()
{
	if (!Definition || !Definition->bBadgeLogin || !AccountId.IsNone() || !User.IsValid())
	{
		return;
	}
	const UTerminalSubsystem* Subsystem = GetTerminalSubsystem();
	if (!Subsystem)
	{
		return;
	}
	for (const FTerminalAccount& Account : Definition->Accounts)
	{
		if (Account.Badge.IsValid() && Subsystem->HoldsBadge(User.Get(), Account.Badge))
		{
			LoginAs(Account.Id, true);
			return;
		}
	}
}

// =============================================================================================
// Documents, commands, cameras
// =============================================================================================

void UTerminalSession::OpenDocument(FName DocumentId)
{
	const FTerminalDocument* Doc = Definition ? Definition->FindDocument(DocumentId) : nullptr;
	if (!Doc)
	{
		UE_LOG(LogTerminals, Warning, TEXT("[Terminals] %s: document '%s' does not exist."), *GetTerminalIdString(), *DocumentId.ToString());
		return;
	}
	const FTerminalLock Lock = Doc->Lock;
	RequestAccess(Lock, MakeLockKey(Lock, TEXT("doc.") + DocumentId.ToString()), Display(Doc->Title), [this, DocumentId]()
	{
		const FTerminalDocument* Opened = Definition ? Definition->FindDocument(DocumentId) : nullptr;
		if (!Opened)
		{
			return;
		}
		OpenDocumentId = DocumentId;
		DocumentScroll = 0;
		UTerminalSubsystem* Subsystem = GetTerminalSubsystem();
		const FName Key = MakeDocumentKey(DocumentId);
		if (Subsystem && !Subsystem->IsDocumentRead(Key))
		{
			Subsystem->MarkDocumentRead(Key);
			Publish(TerminalTags::Event_Terminal_DocumentRead, DocumentId, Opened->Teaches);
		}
		if (Subsystem && !Opened->Teaches.IsEmpty())
		{
			Subsystem->Teach(Opened->Teaches, Terminal.Get());
		}
		SetMode(ETerminalMode::Document);
	});
}

FTerminalCommandContext UTerminalSession::MakeCommandContext(const FTerminalCommand& Command) const
{
	FTerminalCommandContext Context;
	Context.Terminal = Terminal.Get();
	Context.User = User.Get();
	Context.Command = Command;
	Context.LinkedActor = Terminal.IsValid() ? Terminal->FindLinkedActor(Command.Link) : nullptr;
	Context.Rights = GetRights();
	return Context;
}

void UTerminalSession::RunCommand(const FTerminalCommand& Command)
{
	const float Delay = Command.Delay >= 0.f ? Command.Delay : UTerminalSettings::Get()->DefaultCommandDelay;
	StartBusy(Display(Txt(TEXT("Terminals.Processing"), LOCTEXT("Processing", "PROCESSING"))), Delay, [this, Command]()
	{
		UTerminalSubsystem* Subsystem = GetTerminalSubsystem();
		FTerminalCommandResult Result = Subsystem ? Subsystem->ExecuteCommand(MakeCommandContext(Command)) : FTerminalCommandResult::Fail();
		OnSound.Broadcast(Result.bSuccess ? ETerminalSound::Accept : ETerminalSound::Deny);
		if (Result.bSuccess && Result.bOpenDocument)
		{
			OpenDocumentId = NAME_None;
			LiveDocument = Result.Document;
			DocumentScroll = 0;
			SetMode(ETerminalMode::Document);
			return;
		}
		TArray<FString> Lines;
		if (Result.Lines.Num() == 0)
		{
			Lines.Add(Display(Result.bSuccess ? Txt(TEXT("Terminals.Done"), LOCTEXT("Done", "DONE.")) : Txt(TEXT("Terminals.Failed"), LOCTEXT("Failed", "FAILED."))));
		}
		for (const FText& Line : Result.Lines)
		{
			Lines.Append(Wrap(Display(Line)));
		}
		ShowMessage(Lines, Result.bSuccess ? ETerminalLineStyle::Normal : ETerminalLineStyle::Alert);
	});
}

TArray<FName> UTerminalSession::GetCameraLinks() const
{
	return Terminal.IsValid() ? Terminal->GetCameraLinks() : TArray<FName>();
}

void UTerminalSession::OpenCamera(FName Link)
{
	StopCamera();
	CameraLink = Link;
	UTexture* Picture = Terminal.IsValid() ? Terminal->StartCameraFeed(Link) : nullptr;
	if (!Picture)
	{
		CameraLink = NAME_None;
		ShowMessage({ Display(Txt(TEXT("Terminals.NoSignal"), LOCTEXT("NoSignal", "NO SIGNAL"))) }, ETerminalLineStyle::Alert);
		return;
	}
	Mode = ETerminalMode::Camera;
	ModeTime = 0.f;
	RebuildScreen(false);
	Screen.Picture = Picture;
}

void UTerminalSession::StopCamera()
{
	if (!CameraLink.IsNone() && Terminal.IsValid())
	{
		Terminal->StopCameraFeed();
	}
	CameraLink = NAME_None;
	Screen.Picture = nullptr;
}

#undef LOCTEXT_NAMESPACE
