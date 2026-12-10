#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ItemFragment.h"
#include "CrewMomentItemFragments.generated.h"

class USoundBase;

/** This item is a record (or a music roll, a tape) for a record player spot. Kept in the collection once put on. */
UCLASS(meta = (DisplayName = "Crew Moments: Record"))
class CREWMOMENTS_API UCrewRecordFragment : public UItemFragment
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Record")
	TObjectPtr<USoundBase> Music;

	/** Empty = the item's name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Record")
	FText Title;

	/** Members who love it: extra relief, and its scenes may need them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Record")
	TArray<FName> FavouriteOf;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Record", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FavouriteRelief01 = 0.15f;

	/** Extra scene context while it plays (Moment.Music.Jazz...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Record", meta = (Categories = "Moment"))
	FGameplayTag SceneContext;
};

/** This item belongs to a crew member (a photo, a letter, a figurine): give it back at a keepsake spot. */
UCLASS(meta = (DisplayName = "Crew Moments: Keepsake"))
class CREWMOMENTS_API UCrewKeepsakeFragment : public UItemFragment
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Keepsake")
	FName OwnerId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Keepsake", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float OwnerRelief01 = 0.35f;

	/** The others are touched too. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Keepsake", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float OthersRelief01 = 0.05f;

	/** The scene of this keepsake (Moment.Keepsake.NadiaPhoto): usually a confidence. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Keepsake", meta = (Categories = "Moment"))
	FGameplayTag SceneContext;
};
