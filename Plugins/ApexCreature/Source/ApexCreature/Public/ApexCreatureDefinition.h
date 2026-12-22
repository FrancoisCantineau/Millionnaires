#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ApexCreatureDefinition.generated.h"

class APawn;

/**
 * The apex creature as data: how rare it is, how it travels, how it announces itself, when it leaves.
 * "Hours" are in-game hours (game clock), "Seconds" are real seconds.
 */
UCLASS(BlueprintType)
class APEXCREATURE_API UApexCreatureDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apex")
	FText DisplayName;

	/** Its body: any pawn with its own AI. Empty = it stays an unseen presence. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apex")
	TSoftClassPtr<APawn> PawnClass;

	// --- Rarity ---

	/** No visit before this long in a new game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity", meta = (ClampMin = "0.0"))
	float GraceHours = 20.f;

	/** Hours to get hungry with no help. What the player does (bridges, AddAppetite) makes it shorter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity", meta = (ClampMin = "0.1"))
	float HoursToHunger = 24.f;

	/** Rest after a visit, before hunger starts to rise again (random in range). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	FVector2D RestHours = FVector2D(10.f, 18.f);

	/** The rest is this much longer after it was driven off or starved. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity", meta = (ClampMin = "1.0"))
	float DrivenOffRestMultiplier = 1.8f;

	// --- Travel (no level needed) ---

	/** A visit lasts this long at most, unless it is with the player when time is up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Travel", meta = (ClampMin = "0.1"))
	float VisitHours = 7.f;

	/** Time spent in a zone before the next one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Travel")
	FVector2D HoursPerZone = FVector2D(0.6f, 1.2f);

	/** How much more it wants to go where the player is (0 = it does not care). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Travel", meta = (ClampMin = "0.0"))
	float PlayerPull = 1.5f;

	// --- Encounter ---

	/** Omens last this long before it takes a body. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	FVector2D OmenSeconds = FVector2D(25.f, 45.f);

	/** Distance from the player at which it appears (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	FVector2D AppearDistance = FVector2D(1800.f, 4000.f);

	/** It gives up after this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = "5.0"))
	float MaxBodySeconds = 240.f;

	/** Beyond this distance the player got away: it goes back to travelling (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = "500.0"))
	float LoseDistance = 7000.f;

	/** With nothing left to feed on in the zone, it leaves after this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = "1.0"))
	float StarveSeconds = 30.f;

	/** Its light goes out over this long when it leaves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = "0.0"))
	float FadeSeconds = 3.f;

	/** Share of its hunger satisfied by catching the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TouchSatiety = 0.4f;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("ApexCreature"), GetFName());
	}
};
