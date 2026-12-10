#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/EngineTypes.h"
#include "GameplayTagContainer.h"
#include "UpgradeSettings.generated.h"

class UCraftRecipe;
class UUpgradeDefinition;
class UUpgradeExtension;
class UUpgradeWorkbenchWidget;

/** Project Settings > Game > Upgrades. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Upgrades"))
class UPGRADES_API UUpgradeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Finds every Upgrade Definition and Craft Recipe asset at startup. */
	UPROPERTY(Config, EditAnywhere, Category = "Assets")
	bool bAutoDiscoverAssets = true;

	/** Limit discovery to these folders (empty = whole project). */
	UPROPERTY(Config, EditAnywhere, Category = "Assets", meta = (ContentDir, EditCondition = "bAutoDiscoverAssets"))
	TArray<FDirectoryPath> DiscoveryPaths;

	/** Always known, even with discovery off. */
	UPROPERTY(Config, EditAnywhere, Category = "Assets")
	TArray<TSoftObjectPtr<UUpgradeDefinition>> Upgrades;

	UPROPERTY(Config, EditAnywhere, Category = "Assets")
	TArray<TSoftObjectPtr<UCraftRecipe>> Recipes;

	/** Upgrades installed at the same time (work hours running). 0 = no limit. A busy workshop is a choice. */
	UPROPERTY(Config, EditAnywhere, Category = "Work", meta = (ClampMin = "0"))
	int32 MaxParallelJobs = 1;

	/** Money used by prices that name none. */
	UPROPERTY(Config, EditAnywhere, Category = "Money")
	FGameplayTag DefaultCurrency;

	/** Extensions created on top of the native ones found automatically (Blueprint subclasses...). */
	UPROPERTY(Config, EditAnywhere, Category = "Extensions")
	TArray<TSoftClassPtr<UUpgradeExtension>> ExtraExtensions;

	/** Screen opened by workbenches that set none. Empty = the plain built-in screen. */
	UPROPERTY(Config, EditAnywhere, Category = "Workbench")
	TSoftClassPtr<UUpgradeWorkbenchWidget> DefaultWorkbenchWidget;

	/** Knowledge learned through the event bus (Event.Knowledge.Learned, AdditionalTags) also teaches
	 *  schematics of the same name: a crew conversation or a document can reveal an upgrade. */
	UPROPERTY(Config, EditAnywhere, Category = "Schematics")
	bool bLearnFromKnowledgeEvents = true;

	UPROPERTY(Config, EditAnywhere, Category = "Schematics", meta = (EditCondition = "bLearnFromKnowledgeEvents"))
	FName KnowledgeLearnedEvent = TEXT("Event.Knowledge.Learned");
};
