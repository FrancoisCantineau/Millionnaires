#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UObject/SoftObjectPtr.h"
#include "BagScreenSettings.generated.h"

class UBagScreenWidget;
class UInputAction;

/** Project Settings > Game > Bag Screen. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Bag Screen"))
class BAGSCREEN_API UBagScreenSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Input action that opens the bag. Its keys also close it. Opening it goes through the forwarded input
	 *  Action.Inventory.Open, not through this. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Bag")
	TSoftObjectPtr<UInputAction> OpenAction;

	/** Another look. None = the built-in one. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Bag")
	TSoftClassPtr<UBagScreenWidget> WidgetClass;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Bag")
	int32 ZOrder = 45;

	/** Bus events that close the bag when the player is their Sender or Instigator. Names, so that the plugins that
	 *  publish them can be absent. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Bag")
	TArray<FName> CloseOnEvents = { TEXT("Event.Crew.MemberDown"), TEXT("Event.Player.KnockedOut"), TEXT("Event.Ending.Begins"),
		TEXT("Event.Remote.Linked") };
};
