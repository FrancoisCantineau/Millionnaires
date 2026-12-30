#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "DispatchRadioLines.generated.h"

/**
 * What the crew says on the radio at each step of a mission. One line is picked at random.
 * Placeholders: {Agent}, {Zone}, {Resource}, {Amount}. Mission events have their own lines.
 */
UCLASS(BlueprintType)
class DISPATCH_API UDispatchRadioLines : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> Departure;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> Arrival;

	/** Work done, objective met. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> WorkSuccess;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> WorkPartial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> WorkFailure;

	/** The zone had almost nothing left. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> ZoneEmpty;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> BackInShip;

	/** Said by the others when an agent is lost. {Agent} = the lost one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> AgentLost;

	/** System line when the whole team is gone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> SignalLost;

	/** Answer to a recall order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> Recalled;

	/** Agent refusing to go out (too stressed). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> Refusal;

	/** System alert when a supply runs low. {Resource}, {Amount} = days left. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> LowSupply;

	/** A survivor joins. {Agent} = the newcomer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> Recruited;

	/** An agent got hurt. {Agent} = the wounded one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> AgentInjured;

	/** A piece of gear broke. {Agent} = carrier, {Resource} = gear name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> GearBroken;

	/** System alert when a supply is out. {Resource}. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> SupplyOut;

	/** An agent panics on the radio (high stress). {Agent}. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> Panic;

	/** Said by the others when an agent runs off in the zone. {Agent} = the one who ran. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> Fled;

	/** An agent goes to sleep. {Agent}. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> Resting;

	/** A missing agent is back. {Agent}. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> AgentFound;

	/** How {Resource} is said (Resource.Food -> "vivres"). A tag without entry uses its parent's, then its last word. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Names", meta = (Categories = "Resource"))
	TMap<FGameplayTag, FText> ResourceNames;

	/** Spoken name of a resource (see ResourceNames). */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Radio")
	FText GetResourceName(FGameplayTag Resource) const;

	/** Name of the property Lines is ("Departure"). None for lines that are not one of these lists. */
	FName FindListName(const TArray<FDispatchRadioLine>& Lines) const;

	/** Fills empty lists with short English defaults (used when no asset is set). */
	void FillMissingWithDefaults();
};
