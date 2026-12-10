#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SurvivorTypes.h"
#include "SurvivorDefinition.generated.h"

/**
 * A survivor as data: who it is, how honest, its deals in order and what it says.
 * Right click > Miscellaneous > Data Asset > SurvivorDefinition, then set it on the NPC's
 * USurvivorComponent.
 */
UCLASS(BlueprintType)
class SURVIVORS_API USurvivorDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survivor")
	FText DisplayName;

	/** Who it is, for a codex or a board. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survivor", meta = (MultiLine = true))
	FText Description;

	/** 1 = always keeps its word. 0 = breaks every promise it can. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survivor", meta = (ClampMin = "0", ClampMax = "1"))
	float Honesty = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survivor", meta = (ClampMin = "0", ClampMax = "100"))
	float StartingTrust = 10.f;

	/** Opens its door by itself at this trust, once it has no deal left to offer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survivor", meta = (ClampMin = "0", ClampMax = "100"))
	float TrustToOpen = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survivor")
	bool bOpensWhenTrusted = true;

	/** Offered in order, each once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deals", meta = (TitleProperty = "DealId"))
	TArray<FSurvivorDeal> Deals;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TArray<FSurvivorLine> GreetingLines;

	/** Nothing left to offer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TArray<FSurvivorLine> IdleLines;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TArray<FSurvivorLine> OpenDoorLines;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TArray<FSurvivorLine> HostileLines;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TArray<FSurvivorLine> DetainedLines;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("SurvivorDefinition"), GetFName());
	}
};
