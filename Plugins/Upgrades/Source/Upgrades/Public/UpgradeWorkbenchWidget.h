#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UpgradeSubsystem.h"
#include "UpgradeWorkbenchWidget.generated.h"

class AUpgradeWorkbench;
class UButton;
class UItemDefinition;
class UScrollBox;
class UTextBlock;
class UUpgradeWorkbenchWidget;

/** Click target of one row of the built-in screen: remembers which row it is. */
UCLASS()
class UPGRADES_API UUpgradeWorkbenchRowHandler : public UObject
{
	GENERATED_BODY()

public:
	void Setup(UUpgradeWorkbenchWidget* InOwner, int32 InRowIndex);

	UFUNCTION()
	void HandleClicked();

private:
	TWeakObjectPtr<UUpgradeWorkbenchWidget> Owner;
	int32 RowIndex = INDEX_NONE;
};

/**
 * The workbench screen. Subclass it in a Widget Blueprint to make the real one (use the Get...Offers
 * functions, Buy / Craft / Salvage, and the Refresh event); used as is (C++ class), it builds a plain
 * readable screen by itself, enough to play: one list of upgrades, recipes, salvage and jobs,
 * click a line to do it, Escape or the button to close; or up and down, Enter, all of it with a gamepad too.
 */
UCLASS(Blueprintable)
class UPGRADES_API UUpgradeWorkbenchWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(AUpgradeWorkbench* InWorkbench, AActor* InUser);

	UPROPERTY(BlueprintReadOnly, Category = "Workbench")
	TObjectPtr<AUpgradeWorkbench> Workbench;

	UPROPERTY(BlueprintReadOnly, Category = "Workbench")
	TObjectPtr<AActor> User;

	UFUNCTION(BlueprintPure, Category = "Workbench")
	TArray<FUpgradeOffer> GetUpgradeOffers() const;

	UFUNCTION(BlueprintPure, Category = "Workbench")
	TArray<FUpgradeOffer> GetRecipeOffers() const;

	UFUNCTION(BlueprintPure, Category = "Workbench")
	TArray<UItemDefinition*> GetSalvageableItems() const;

	UFUNCTION(BlueprintCallable, Category = "Workbench")
	bool BuyUpgrade(UUpgradeDefinition* Upgrade);

	UFUNCTION(BlueprintCallable, Category = "Workbench")
	bool CraftRecipe(UCraftRecipe* Recipe);

	UFUNCTION(BlueprintCallable, Category = "Workbench")
	bool SalvageItem(UItemDefinition* Item);

	UFUNCTION(BlueprintCallable, Category = "Workbench")
	void CloseWorkbench();

	/** Lists changed (something bought, crafted, a job progressed). The built-in screen rebuilds its rows. */
	UFUNCTION(BlueprintNativeEvent, Category = "Workbench")
	void Refresh();

	/** A result or a refusal to show ("Not enough scrap metal"). */
	UFUNCTION(BlueprintNativeEvent, Category = "Workbench")
	void ShowMessage(const FText& Message);

	/** Built-in screen: a row was clicked. */
	void HandleRowClicked(int32 RowIndex);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	/** Before the buttons: a click leaves the keyboard to one of them. */
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	enum class ERowKind : uint8 { Upgrade, Recipe, Salvage };
	struct FRow
	{
		ERowKind Kind = ERowKind::Upgrade;
		TWeakObjectPtr<UUpgradeDefinition> Upgrade;
		TWeakObjectPtr<UCraftRecipe> Recipe;
		TWeakObjectPtr<UItemDefinition> Item;
	};

	UFUNCTION()
	void HandleUpgradesChanged();

	UFUNCTION()
	void HandleCloseClicked();

	void BuildDefaultLayout();
	void RebuildDefaultRows();
	void AddSectionTitle(const FText& Title);
	void AddRow(const FRow& Row, const FText& Text, bool bEnabled);
	FText DescribeOffer(const FUpgradeOffer& Offer) const;
	UUpgradeSubsystem* GetUpgradeSubsystem() const;

	void Select(int32 RowIndex);
	void UpdateHint();

	bool bBuiltInLayout = false;
	/** Row lit for the keyboard and the gamepad. None until one of them is used. */
	int32 SelectedRow = INDEX_NONE;
	FDelegateHandle DeviceHandle;
	/** Rows are rebuilt on the next tick, never inside a click on one of them. */
	bool bRowsDirty = false;
	float RefreshAccumulator = 0.f;
	TArray<FRow> Rows;

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> List;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MessageText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HintText;

	/** One for each row. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> RowButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UUpgradeWorkbenchRowHandler>> RowHandlers;
};
