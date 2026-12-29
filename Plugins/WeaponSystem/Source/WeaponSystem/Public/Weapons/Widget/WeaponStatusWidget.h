#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WeaponStatusWidget.generated.h"

class UTextBlock;

/**
 * One short line at the bottom of the screen ("Jammed! Reload to clear it"). Works as is; a widget Blueprint
 * child can lay it out with a Text Block named StatusText, or override Show Status / Hide Status.
 */
UCLASS(Blueprintable)
class WEAPONSYSTEM_API UWeaponStatusWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Weapon")
	void ShowStatus(const FText& Text);

	UFUNCTION(BlueprintNativeEvent, Category = "Weapon")
	void HideStatus();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UPROPERTY(BlueprintReadOnly, Category = "Weapon", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusText = nullptr;
};
