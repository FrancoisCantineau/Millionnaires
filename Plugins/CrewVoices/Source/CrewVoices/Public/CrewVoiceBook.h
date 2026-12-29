#pragma once

#include "CoreMinimal.h"
#include "CrewVoicesTypes.h"
#include "Engine/DataAsset.h"
#include "CrewVoiceBook.generated.h"

/** The characters, what they react to, and everything they can say. */
UCLASS(BlueprintType)
class CREWVOICES_API UCrewVoiceBook : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Book", meta = (TitleProperty = "Id"))
	TArray<FCrewVoiceCharacter> Characters;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Book", meta = (TitleProperty = "Situation"))
	TArray<FCrewVoiceTrigger> Triggers;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Book")
	TArray<FCrewVoiceHush> Hushes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Book", meta = (TitleProperty = "Situation"))
	TArray<FCrewVoiceEntry> Entries;

	// ---- Silence ----

	/** An entry is not said again before this long. When all of a situation were said, nobody talks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Silence", meta = (ClampMin = "0.0", Units = "s"))
	float RepeatSeconds = 2700.f;

	/** Reactions of a priority lower than this are chatter: the hushes and the gap below hold them back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Silence")
	int32 ChatterBelow = 50;

	/** At least this long between a line of the crew and the next chatter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Silence", meta = (ClampMin = "0.0", Units = "s"))
	float ChatterGapSeconds = 20.f;

	/** Someone this stressed often does not answer chatter at all... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Silence", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MuteStress01 = 0.85f;

	/** ...this often. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Silence", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MuteChance = 0.35f;

	// ---- Breaking the silence ----

	/** Situation played when the radio was silent for a while and the player is away. None = never. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Idle")
	FName IdleSituation;

	/** How long the silence lasts first (a new length each time). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Idle")
	FVector2D IdleSeconds = FVector2D(150.0, 270.0);

	const FCrewVoiceCharacter* FindCharacter(FName Id) const
	{
		return Characters.FindByPredicate([Id](const FCrewVoiceCharacter& C) { return C.Id == Id; });
	}
};
