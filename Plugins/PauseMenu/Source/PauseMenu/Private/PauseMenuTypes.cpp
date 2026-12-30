#include "PauseMenuTypes.h"

namespace PauseMenuPage
{
	const FName Main(TEXT("Main"));
	const FName Options(TEXT("Options"));
	const FName Accessibility(TEXT("Accessibility"));
	const FName Controls(TEXT("Controls"));
	const FName Keys(TEXT("Keys"));
	const FName Display(TEXT("Display"));
	const FName Quality(TEXT("Quality"));
	const FName Sound(TEXT("Sound"));
	const FName Interface(TEXT("Interface"));
	const FName Language(TEXT("Language"));
	const FName Load(TEXT("Load"));
	const FName Quit(TEXT("Quit"));
	const FName KeepVideo(TEXT("KeepVideo"));
}

void FPauseMenuRows::AddPage(FName Id, const FText& Label, int32 Order)
{
	if (Pages.ContainsByPredicate([Id](const FPauseMenuPageInfo& Page) { return Page.Id == Id; }))
	{
		return;
	}
	FPauseMenuPageInfo Page;
	Page.Id = Id;
	Page.Label = Label;
	Page.Order = Order;
	Pages.Add(Page);
}

FPauseMenuRow& FPauseMenuRows::Add(EPauseMenuRow Kind, FName Page, FName Id, const FText& Label)
{
	FPauseMenuRow& Row = Rows.AddDefaulted_GetRef();
	Row.Kind = Kind;
	Row.Page = Page;
	Row.Id = Id;
	Row.Label = Label;
	return Row;
}

FPauseMenuRow& FPauseMenuRows::AddHeading(FName Page, const FText& Label)
{
	return Add(EPauseMenuRow::Heading, Page, NAME_None, Label);
}

FPauseMenuRow& FPauseMenuRows::AddAction(FName Page, FName Id, const FText& Label, TFunction<void()> Run)
{
	FPauseMenuRow& Row = Add(EPauseMenuRow::Action, Page, Id, Label);
	Row.Run = MoveTemp(Run);
	return Row;
}

FPauseMenuRow& FPauseMenuRows::AddToggle(FName Page, FName Id, const FText& Label, TFunction<bool()> Get, TFunction<void(bool)> Set, bool bDefault)
{
	FPauseMenuRow& Row = Add(EPauseMenuRow::Toggle, Page, Id, Label);
	Row.Get = [Get]() { return Get() ? 1.f : 0.f; };
	Row.Set = [Set](float Value) { Set(Value > 0.5f); };
	Row.Reset = [Set, bDefault]() { Set(bDefault); };
	return Row;
}

FPauseMenuRow& FPauseMenuRows::AddSlider(FName Page, FName Id, const FText& Label, float Min, float Max, float Step,
	TFunction<float()> Get, TFunction<void(float)> Set, float Default)
{
	FPauseMenuRow& Row = Add(EPauseMenuRow::Slider, Page, Id, Label);
	Row.Min = Min;
	Row.Max = Max;
	Row.Step = Step;
	Row.Get = MoveTemp(Get);
	Row.Set = Set;
	Row.Reset = [Set, Default]() { Set(Default); };
	return Row;
}

FPauseMenuRow& FPauseMenuRows::AddChoice(FName Page, FName Id, const FText& Label, const TArray<FText>& Choices,
	TFunction<int32()> Get, TFunction<void(int32)> Set, int32 Default)
{
	FPauseMenuRow& Row = Add(EPauseMenuRow::Choice, Page, Id, Label);
	Row.Choices = Choices;
	Row.Get = [Get]() { return static_cast<float>(Get()); };
	Row.Set = [Set](float Value) { Set(FMath::RoundToInt(Value)); };
	Row.Reset = [Set, Default]() { Set(Default); };
	return Row;
}

FPauseMenuRow& FPauseMenuRows::AddKey(FName Page, FName Id, const FText& Label, bool bGamepad,
	TFunction<FKey()> Get, TFunction<FText(const FKey&)> Set)
{
	FPauseMenuRow& Row = Add(EPauseMenuRow::Key, Page, Id, Label);
	Row.bGamepadKey = bGamepad;
	Row.GetKey = MoveTemp(Get);
	Row.SetKey = MoveTemp(Set);
	return Row;
}
