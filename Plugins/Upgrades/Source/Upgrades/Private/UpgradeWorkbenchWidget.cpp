#include "UpgradeWorkbenchWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Input/PlayerDevice.h"
#include "InputCoreTypes.h"
#include "ItemDefinition.h"
#include "Text/GameTextSettings.h"
#include "UpgradeItemFragments.h"
#include "UpgradeWorkbench.h"

#define LOCTEXT_NAMESPACE "UpgradeWorkbenchWidget"

namespace UpgradeWorkbenchWidgetPrivate
{
	UTextBlock* MakeText(UWidgetTree* Tree, const FText& Text, int32 Size, const FLinearColor& Color)
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Text);
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = Size;
		Block->SetFont(Font);
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetAutoWrapText(true);
		return Block;
	}

	FLinearColor ColorFor(EUpgradeOfferState State)
	{
		switch (State)
		{
		case EUpgradeOfferState::Available:        return FLinearColor(0.85f, 0.95f, 0.85f);
		case EUpgradeOfferState::MissingMaterials: return FLinearColor(0.95f, 0.75f, 0.45f);
		case EUpgradeOfferState::Busy:             return FLinearColor(0.55f, 0.75f, 0.95f);
		case EUpgradeOfferState::Maxed:            return FLinearColor(0.5f, 0.5f, 0.5f);
		default:                                   return FLinearColor(0.6f, 0.45f, 0.45f);
		}
	}

	const FLinearColor TitleColor(0.95f, 0.85f, 0.6f);
	const FLinearColor RowBackground(0.05f, 0.055f, 0.06f, 1.f);
	const FLinearColor SelectedBackground(0.30f, 0.25f, 0.13f, 1.f);
}

// ---------------------------------------------------------------------------------------------
// Row click
// ---------------------------------------------------------------------------------------------

void UUpgradeWorkbenchRowHandler::Setup(UUpgradeWorkbenchWidget* InOwner, int32 InRowIndex)
{
	Owner = InOwner;
	RowIndex = InRowIndex;
}

void UUpgradeWorkbenchRowHandler::HandleClicked()
{
	if (UUpgradeWorkbenchWidget* Widget = Owner.Get())
	{
		Widget->HandleRowClicked(RowIndex);
	}
}

// ---------------------------------------------------------------------------------------------
// Screen
// ---------------------------------------------------------------------------------------------

void UUpgradeWorkbenchWidget::Setup(AUpgradeWorkbench* InWorkbench, AActor* InUser)
{
	Workbench = InWorkbench;
	User = InUser;
}

UUpgradeSubsystem* UUpgradeWorkbenchWidget::GetUpgradeSubsystem() const
{
	return UUpgradeSubsystem::Get(this);
}

TArray<FUpgradeOffer> UUpgradeWorkbenchWidget::GetUpgradeOffers() const
{
	const UUpgradeSubsystem* Upgrades = GetUpgradeSubsystem();
	return Upgrades ? Upgrades->GetUpgradeOffers(User, Workbench) : TArray<FUpgradeOffer>();
}

TArray<FUpgradeOffer> UUpgradeWorkbenchWidget::GetRecipeOffers() const
{
	const UUpgradeSubsystem* Upgrades = GetUpgradeSubsystem();
	return Upgrades ? Upgrades->GetRecipeOffers(User, Workbench) : TArray<FUpgradeOffer>();
}

TArray<UItemDefinition*> UUpgradeWorkbenchWidget::GetSalvageableItems() const
{
	const UUpgradeSubsystem* Upgrades = GetUpgradeSubsystem();
	return Upgrades ? Upgrades->GetSalvageableItems(User, Workbench) : TArray<UItemDefinition*>();
}

bool UUpgradeWorkbenchWidget::BuyUpgrade(UUpgradeDefinition* Upgrade)
{
	UUpgradeSubsystem* Upgrades = GetUpgradeSubsystem();
	FText Result;
	const bool bDone = Upgrades && Upgrades->BuyUpgrade(Upgrade, User, Workbench, Result);
	ShowMessage(Result);
	Refresh();
	return bDone;
}

bool UUpgradeWorkbenchWidget::CraftRecipe(UCraftRecipe* Recipe)
{
	UUpgradeSubsystem* Upgrades = GetUpgradeSubsystem();
	FText Result;
	const bool bDone = Upgrades && Upgrades->CraftRecipe(Recipe, User, Workbench, Result);
	ShowMessage(Result);
	Refresh();
	return bDone;
}

bool UUpgradeWorkbenchWidget::SalvageItem(UItemDefinition* Item)
{
	UUpgradeSubsystem* Upgrades = GetUpgradeSubsystem();
	FText Result;
	const bool bDone = Upgrades && Upgrades->SalvageItem(Item, User, Workbench, Result);
	ShowMessage(Result);
	Refresh();
	return bDone;
}

void UUpgradeWorkbenchWidget::CloseWorkbench()
{
	if (Workbench)
	{
		Workbench->Close();
	}
	else
	{
		RemoveFromParent();
	}
}

void UUpgradeWorkbenchWidget::Refresh_Implementation()
{
	if (bBuiltInLayout)
	{
		bRowsDirty = true;
	}
}

void UUpgradeWorkbenchWidget::ShowMessage_Implementation(const FText& Message)
{
	if (MessageText)
	{
		MessageText->SetText(Message);
	}
}

void UUpgradeWorkbenchWidget::HandleUpgradesChanged()
{
	Refresh();
}

void UUpgradeWorkbenchWidget::HandleCloseClicked()
{
	CloseWorkbench();
}

void UUpgradeWorkbenchWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UUpgradeSubsystem* Upgrades = GetUpgradeSubsystem())
	{
		Upgrades->OnUpgradesChanged.AddUniqueDynamic(this, &UUpgradeWorkbenchWidget::HandleUpgradesChanged);
	}
	DeviceHandle = PlayerDevice::OnChanged().AddUObject(this, &UUpgradeWorkbenchWidget::UpdateHint);
	if (bBuiltInLayout)
	{
		PlayerDevice::SetScreenReadsGamepad(this, true);
		RebuildDefaultRows();
		if (PlayerDevice::IsUsingGamepad())
		{
			Select(0);
		}
		UpdateHint();
	}
	else
	{
		Refresh();
	}
}

void UUpgradeWorkbenchWidget::NativeDestruct()
{
	PlayerDevice::SetScreenReadsGamepad(this, false);
	PlayerDevice::OnChanged().Remove(DeviceHandle);
	if (UUpgradeSubsystem* Upgrades = GetUpgradeSubsystem())
	{
		Upgrades->OnUpgradesChanged.RemoveDynamic(this, &UUpgradeWorkbenchWidget::HandleUpgradesChanged);
	}
	Super::NativeDestruct();
}

void UUpgradeWorkbenchWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (bRowsDirty)
	{
		bRowsDirty = false;
		RebuildDefaultRows();
	}
	// Jobs progress on the game clock: show it about once a second.
	RefreshAccumulator += InDeltaTime;
	if (RefreshAccumulator >= 1.f)
	{
		RefreshAccumulator = 0.f;
		const UUpgradeSubsystem* Upgrades = GetUpgradeSubsystem();
		if (Upgrades && Upgrades->GetJobs().Num() > 0)
		{
			Refresh();
		}
	}
}

FReply UUpgradeWorkbenchWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::Tab || Key == EKeys::Gamepad_FaceButton_Right)
	{
		CloseWorkbench();
		return FReply::Handled();
	}
	if (!bBuiltInLayout)
	{
		return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
	}
	const int32 Count = Rows.Num();
	if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up)
	{
		Select(Count > 0 ? (FMath::Max(SelectedRow, 0) + Count - 1) % Count : INDEX_NONE);
		return FReply::Handled();
	}
	if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down)
	{
		Select(Count > 0 ? (SelectedRow + 1) % Count : INDEX_NONE);
		return FReply::Handled();
	}
	if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		if (!InKeyEvent.IsRepeat()) // the button that opened the workbench, still held
		{
			HandleRowClicked(SelectedRow);
		}
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

void UUpgradeWorkbenchWidget::Select(int32 RowIndex)
{
	using namespace UpgradeWorkbenchWidgetPrivate;
	SelectedRow = RowButtons.IsValidIndex(RowIndex) ? RowIndex : INDEX_NONE;
	for (int32 Index = 0; Index < RowButtons.Num(); ++Index)
	{
		if (RowButtons[Index])
		{
			RowButtons[Index]->SetBackgroundColor(Index == SelectedRow ? SelectedBackground : RowBackground);
		}
	}
	if (List && SelectedRow != INDEX_NONE)
	{
		List->ScrollWidgetIntoView(RowButtons[SelectedRow], /*AnimateScroll*/ false);
	}
}

void UUpgradeWorkbenchWidget::UpdateHint()
{
	if (!HintText)
	{
		return;
	}
	HintText->SetText(PlayerDevice::IsUsingGamepad()
		? FText::Format(GameText::Get(TEXT("Upgrades.Screen.HintPad"), LOCTEXT("HintPad", "Up, down: choose. {0}: do it. {1}: leave. The ship's clock keeps running.")),
			PlayerDevice::GetKeyName(EKeys::Gamepad_FaceButton_Bottom), PlayerDevice::GetKeyName(EKeys::Gamepad_FaceButton_Right))
		: GameText::Get(TEXT("Upgrades.Screen.Hint"), LOCTEXT("Hint", "Click a line to do it, or use the arrows and Enter. Escape to leave. The ship's clock keeps running.")));
}

// ---------------------------------------------------------------------------------------------
// Built-in screen (used when no Widget Blueprint designs one)
// ---------------------------------------------------------------------------------------------

TSharedRef<SWidget> UUpgradeWorkbenchWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (!WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

void UUpgradeWorkbenchWidget::BuildDefaultLayout()
{
	using namespace UpgradeWorkbenchWidgetPrivate;
	bBuiltInLayout = true;

	UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
	Background->SetBrushColor(FLinearColor(0.008f, 0.01f, 0.012f, 0.93f));
	Background->SetPadding(FMargin(120.f, 60.f));
	WidgetTree->RootWidget = Background;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	Background->SetContent(Column);

	const FText Name = (Workbench && !Workbench->StationName.IsEmpty())
		? Workbench->StationName
		: GameText::Get(TEXT("Upgrades.Screen.Title"), LOCTEXT("Title", "WORKBENCH"));
	UTextBlock* Title = MakeText(WidgetTree, Name, 30, TitleColor);
	Column->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));

	HintText = MakeText(WidgetTree, FText::GetEmpty(), 14, FLinearColor(0.6f, 0.6f, 0.6f));
	UpdateHint();
	Column->AddChildToVerticalBox(HintText)->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));

	MessageText = MakeText(WidgetTree, FText::GetEmpty(), 18, FLinearColor(1.f, 0.9f, 0.5f));
	Column->AddChildToVerticalBox(MessageText)->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));

	List = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("List"));
	UVerticalBoxSlot* ListSlot = Column->AddChildToVerticalBox(List);
	ListSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UButton* CloseButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("CloseButton"));
	CloseButton->SetBackgroundColor(RowBackground);
	CloseButton->AddChild(MakeText(WidgetTree, GameText::Get(TEXT("Upgrades.Screen.Close"), LOCTEXT("Close", "Leave")), 18, FLinearColor::White));
	CloseButton->OnClicked.AddUniqueDynamic(this, &UUpgradeWorkbenchWidget::HandleCloseClicked);
	UVerticalBoxSlot* CloseSlot = Column->AddChildToVerticalBox(CloseButton);
	CloseSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
	CloseSlot->SetHorizontalAlignment(HAlign_Left);
}

void UUpgradeWorkbenchWidget::AddSectionTitle(const FText& Title)
{
	using namespace UpgradeWorkbenchWidgetPrivate;
	UTextBlock* Block = MakeText(WidgetTree, Title, 20, TitleColor);
	if (UScrollBoxSlot* TitleSlot = Cast<UScrollBoxSlot>(List->AddChild(Block)))
	{
		TitleSlot->SetPadding(FMargin(0.f, 14.f, 0.f, 4.f));
	}
}

void UUpgradeWorkbenchWidget::AddRow(const FRow& Row, const FText& Text, bool bEnabled)
{
	using namespace UpgradeWorkbenchWidgetPrivate;
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	UUpgradeWorkbenchRowHandler* Handler = NewObject<UUpgradeWorkbenchRowHandler>(this);
	Handler->Setup(this, Rows.Num());
	RowHandlers.Add(Handler);
	Button->OnClicked.AddUniqueDynamic(Handler, &UUpgradeWorkbenchRowHandler::HandleClicked);
	Button->SetBackgroundColor(Rows.Num() == SelectedRow ? SelectedBackground : RowBackground);
	RowButtons.Add(Button);
	UTextBlock* Label = MakeText(WidgetTree, Text, 16, bEnabled ? FLinearColor(0.9f, 0.9f, 0.9f) : FLinearColor(0.55f, 0.55f, 0.55f));
	Button->AddChild(Label);
	Rows.Add(Row);
	if (UScrollBoxSlot* RowSlot = Cast<UScrollBoxSlot>(List->AddChild(Button)))
	{
		RowSlot->SetPadding(FMargin(0.f, 3.f));
	}
}

FText UUpgradeWorkbenchWidget::DescribeOffer(const FUpgradeOffer& Offer) const
{
	FString Line = Offer.GetDisplayName().ToString();
	if (Offer.Upgrade)
	{
		Line += FString::Printf(TEXT("   [%d/%d]"), Offer.CurrentRank, Offer.MaxRank);
	}
	if (!Offer.NextDescription.IsEmpty() && Offer.State != EUpgradeOfferState::Maxed)
	{
		Line += TEXT("\n") + Offer.NextDescription.ToString();
	}

	TArray<FString> Costs;
	for (const FUpgradeMaterialStatus& Material : Offer.Materials)
	{
		Costs.Add(FString::Printf(TEXT("%s %d/%d"), Material.Item ? *Material.Item->DisplayName.ToString() : TEXT("?"), Material.Owned, Material.Needed));
	}
	if (Offer.Currency > 0)
	{
		Costs.Add(FText::Format(GameText::Get(TEXT("Upgrades.Screen.Money"), LOCTEXT("MoneyCost", "{0}/{1} cr")),
			FText::AsNumber(Offer.CurrencyOwned), FText::AsNumber(Offer.Currency)).ToString());
	}
	if (Offer.WorkHours > 0.f && Offer.State != EUpgradeOfferState::Maxed)
	{
		Costs.Add(FText::Format(GameText::Get(TEXT("Upgrades.Screen.Hours"), LOCTEXT("Hours", "{0} h of work")),
			FText::AsNumber(Offer.WorkHours)).ToString());
	}
	if (Costs.Num() > 0 && Offer.State != EUpgradeOfferState::Maxed)
	{
		Line += TEXT("\n") + FString::Join(Costs, TEXT("  \u00B7  "));
	}
	if (Offer.State == EUpgradeOfferState::Busy && Offer.WorkProgress01 > 0.f)
	{
		Line += FString::Printf(TEXT("\n%s  %d%%"), *Offer.Reason.ToString(), FMath::RoundToInt(Offer.WorkProgress01 * 100.f));
	}
	else if (Offer.State != EUpgradeOfferState::Available && !Offer.Reason.IsEmpty())
	{
		Line += TEXT("\n> ") + Offer.Reason.ToString();
	}
	return FText::FromString(Line);
}

void UUpgradeWorkbenchWidget::RebuildDefaultRows()
{
	if (!List || !WidgetTree)
	{
		return;
	}
	const float Scroll = List->GetScrollOffset();
	List->ClearChildren();
	Rows.Reset();
	RowHandlers.Reset();
	RowButtons.Reset();

	const TArray<FUpgradeOffer> UpgradeOffers = GetUpgradeOffers();
	if (UpgradeOffers.Num() > 0)
	{
		AddSectionTitle(GameText::Get(TEXT("Upgrades.Screen.Upgrades"), LOCTEXT("SectionUpgrades", "UPGRADES")));
		for (const FUpgradeOffer& Offer : UpgradeOffers)
		{
			FRow Row;
			Row.Kind = ERowKind::Upgrade;
			Row.Upgrade = Offer.Upgrade;
			AddRow(Row, DescribeOffer(Offer), Offer.State == EUpgradeOfferState::Available);
		}
	}

	const TArray<FUpgradeOffer> RecipeOffers = GetRecipeOffers();
	if (RecipeOffers.Num() > 0)
	{
		AddSectionTitle(GameText::Get(TEXT("Upgrades.Screen.Crafting"), LOCTEXT("SectionCrafting", "CRAFTING")));
		for (const FUpgradeOffer& Offer : RecipeOffers)
		{
			FRow Row;
			Row.Kind = ERowKind::Recipe;
			Row.Recipe = Offer.Recipe;
			AddRow(Row, DescribeOffer(Offer), Offer.State == EUpgradeOfferState::Available);
		}
	}

	const TArray<UItemDefinition*> Salvageable = GetSalvageableItems();
	if (Salvageable.Num() > 0)
	{
		AddSectionTitle(GameText::Get(TEXT("Upgrades.Screen.Salvage"), LOCTEXT("SectionSalvage", "TAKE APART")));
		for (UItemDefinition* Item : Salvageable)
		{
			const UUpgradeSalvageFragment* Salvage = Item ? Item->FindFragment<UUpgradeSalvageFragment>() : nullptr;
			if (!Salvage)
			{
				continue;
			}
			TArray<FString> Yield;
			for (const FUpgradeItemAmount& Entry : Salvage->Yield)
			{
				if (Entry.Item)
				{
					Yield.Add(FString::Printf(TEXT("%d %s"), Entry.Count, *Entry.Item->DisplayName.ToString()));
				}
			}
			FRow Row;
			Row.Kind = ERowKind::Salvage;
			Row.Item = Item;
			const FText Text = FText::Format(GameText::Get(TEXT("Upgrades.Screen.SalvageLine"), LOCTEXT("SalvageLine", "{0}\nGives: {1}")),
				Item->DisplayName, FText::FromString(FString::Join(Yield, TEXT(", "))));
			AddRow(Row, Text, true);
		}
	}

	if (Rows.IsEmpty())
	{
		AddSectionTitle(GameText::Get(TEXT("Upgrades.Screen.Empty"), LOCTEXT("Empty", "Nothing to do here yet. Bring back materials and plans.")));
	}
	SelectedRow = Rows.IsEmpty() ? INDEX_NONE : FMath::Min(SelectedRow, Rows.Num() - 1);
	Select(SelectedRow);
	List->SetScrollOffset(Scroll);
}

void UUpgradeWorkbenchWidget::HandleRowClicked(int32 RowIndex)
{
	if (!Rows.IsValidIndex(RowIndex))
	{
		return;
	}
	// Copy: the action rebuilds the rows.
	const FRow Row = Rows[RowIndex];
	switch (Row.Kind)
	{
	case ERowKind::Upgrade:
		BuyUpgrade(Row.Upgrade.Get());
		break;
	case ERowKind::Recipe:
		CraftRecipe(Row.Recipe.Get());
		break;
	case ERowKind::Salvage:
		SalvageItem(Row.Item.Get());
		break;
	}
}

#undef LOCTEXT_NAMESPACE
