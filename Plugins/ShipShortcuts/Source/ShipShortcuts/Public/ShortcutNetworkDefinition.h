#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ShortcutTypes.h"
#include "ShortcutNetworkDefinition.generated.h"

/**
 * The shortcuts of a game and the ordinary ways between its zones: enough to say how far a zone is, with
 * and without what the player opened. Set it in Project Settings > Game > Shortcuts.
 * Right click > Miscellaneous > Data Asset > ShortcutNetworkDefinition.
 */
UCLASS(BlueprintType)
class SHIPSHORTCUTS_API UShortcutNetworkDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Where the trips start (the control room). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Network", meta = (Categories = "Zone"))
	FGameplayTag HomeZone;

	/** Zones not named here count as their parent (Zone.Quarter.Hub -> Zone.Quarter). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Network")
	TArray<FShortcutWalk> Walks;

	/** In the order the lists show them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Network", meta = (TitleProperty = "Name"))
	TArray<FShortcutDef> Shortcuts;

	const FShortcutDef* FindShortcut(const FGameplayTag& Tag) const;

	/** Every zone named by a walk or a shortcut. */
	TArray<FGameplayTag> GetZones() const;

	/** The zone itself, or its nearest parent, among the zones of the network. Invalid if none. */
	FGameplayTag FindNode(const FGameplayTag& Zone) const;

	/** Quickest way with the shortcuts of Open. bForCrew leaves out the ones the crew does not take. False if there is none. */
	bool FindWay(const FGameplayTag& From, const FGameplayTag& To, const FGameplayTagContainer& Open, bool bForCrew,
		float& OutMinutes, TArray<FGameplayTag>& OutShortcuts) const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("ShortcutNetwork"), GetFName());
	}
};
