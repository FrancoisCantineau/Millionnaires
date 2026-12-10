#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "SabotageCase.generated.h"

class ASabotageClue;
class UStaticMesh;
class UTexture2D;

/** Someone (or something) who may be the culprit. */
USTRUCT(BlueprintType)
struct SABOTAGE_API FSabotageSuspect
{
	GENERATED_BODY()

	/** Stable id. Other systems use the same id for the same character (a survivor's SurvivorId...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect")
	FName SuspectId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect")
	TSoftObjectPtr<UTexture2D> Portrait;

	/** Sabotage.SuspectKind.Person, .Machine... (bridges may treat kinds differently). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect", meta = (Categories = "Sabotage.SuspectKind"))
	FGameplayTag Kind;

	/**
	 * What is true about this suspect (Sabotage.Trait.*). Clues reveal the culprit's traits: give each
	 * pair of suspects at least one trait that differs, or they can never be told apart.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect", meta = (Categories = "Sabotage.Trait"))
	FGameplayTagContainer Traits;

	/** Chance to be picked as the culprit, relative to the others. 0 = never the culprit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect", meta = (ClampMin = "0"))
	float CulpritWeight = 1.f;

	/** On the board from the start. Otherwise it appears once met (RevealSuspect). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect")
	bool bKnownFromStart = true;

	/** Zones this suspect prefers to strike when it is the culprit (sites there are picked more often). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect")
	FGameplayTagContainer PreferredZones;
};

/** How a trait reads on the board and what the clue that reveals it looks like. */
USTRUCT(BlueprintType)
struct SABOTAGE_API FSabotageTraitInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait", meta = (Categories = "Sabotage.Trait"))
	FGameplayTag Trait;

	/** On the board: what is known about the culprit ("smokes cigars"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait")
	FText Label;

	/** The clue left on site ("A cigar stub"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait")
	FText ClueTitle;

	/** Shown when the clue is examined ("Still warm. Someone smoked here while cutting the cable."). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait", meta = (MultiLine = true))
	FText ClueDescription;

	/** Mesh of the clue (else the clue class's own mesh). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait")
	TSoftObjectPtr<UStaticMesh> ClueMesh;

	/** Clue actor for this trait (else the case's DefaultClueClass). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait")
	TSubclassOf<ASabotageClue> ClueClass;
};

/** One kind of act the culprit can commit. */
USTRUCT(BlueprintType)
struct SABOTAGE_API FSabotageActSpec
{
	GENERATED_BODY()

	/** Sabotage.Act.Power... A bridge turns it into a real problem (ShipWorld incident...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Act", meta = (Categories = "Sabotage.Act"))
	FGameplayTag ActTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Act")
	FText DisplayName;

	/** Only at sites of these zones (hierarchical). Empty = any site accepting the act. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Act")
	FGameplayTagContainer Zones;

	/** Game seconds the culprit spends at the site before the act: the window to catch it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Act", meta = (ClampMin = "0"))
	float PreparationSeconds = 90.f;

	/** Chance to be picked, relative to the other acts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Act", meta = (ClampMin = "0"))
	float Weight = 1.f;
};

/**
 * An investigation as data: the suspects, what clues look like, the acts and their pace.
 * Right click > Miscellaneous > Data Asset > SabotageCase. Started by Project Settings > Sabotage
 * (Default Case) or USabotageSubsystem::StartCase.
 */
UCLASS(BlueprintType)
class SABOTAGE_API USabotageCase : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Case")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Case", meta = (TitleProperty = "SuspectId"))
	TArray<FSabotageSuspect> Suspects;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Case", meta = (TitleProperty = "Trait"))
	TArray<FSabotageTraitInfo> Traits;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Acts", meta = (TitleProperty = "ActTag"))
	TArray<FSabotageActSpec> Acts;

	/** Game seconds after the case starts before the first act is prepared. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Acts|Pace", meta = (ClampMin = "0"))
	float FirstActAfterSeconds = 600.f;

	/** Game seconds between two acts (random in [X, Y]). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Acts|Pace")
	FVector2D IntervalSeconds = FVector2D(900.f, 1500.f);

	/** The interval is multiplied by this after each act: below 1 the culprit grows bolder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Acts|Pace", meta = (ClampMin = "0.1", ClampMax = "2"))
	float IntervalScalePerAct = 0.85f;

	/** Stops after this many acts (interrupted ones count). 0 = until solved. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Acts|Pace", meta = (ClampMin = "0"))
	int32 MaxActs = 0;

	/** A wrong accusation brings the next act closer: remaining wait multiplied by this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Acts|Pace", meta = (ClampMin = "0", ClampMax = "1"))
	float WrongAccusationDelayScale = 0.5f;

	/** Catching the culprit in the act reveals this many traits at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clues", meta = (ClampMin = "1"))
	int32 TraitsRevealedWhenCaught = 2;

	/** Clue spawned at the site after an act (a trait's ClueClass wins). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clues")
	TSubclassOf<ASabotageClue> DefaultClueClass;

	/** Wrong accusations allowed before the case is lost (the culprit is never caught). 0 = no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accusation", meta = (ClampMin = "0"))
	int32 MaxWrongAccusations = 0;

	const FSabotageSuspect* FindSuspect(FName SuspectId) const;
	const FSabotageTraitInfo* FindTraitInfo(const FGameplayTag& Trait) const;

	/** The trait's board label, or the tag's last part if the case has none. */
	FText GetTraitLabel(const FGameplayTag& Trait) const;

	/** Every trait any suspect has. */
	FGameplayTagContainer GetAllTraits() const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("SabotageCase"), GetFName());
	}

#if WITH_EDITOR
	/** Warns about suspects that no clue can tell apart and traits without a board label. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
