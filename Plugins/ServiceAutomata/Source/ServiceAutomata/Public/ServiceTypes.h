#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ServiceTypes.generated.h"

class USoundBase;
class UServiceTask;

/** Something an automaton says: a subtitle and, optionally, its voice. */
USTRUCT(BlueprintType)
struct SERVICEAUTOMATA_API FServiceLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Line", meta = (MultiLine = true))
	FText Text;

	/** Optional voice. Its length sets how long the line lasts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Line")
	TObjectPtr<USoundBase> Sound;
};

/** Something the player (or a script) can ask: a list of steps. */
USTRUCT(BlueprintType)
struct SERVICEAUTOMATA_API FServiceRequest
{
	GENERATED_BODY()

	/** Used by buttons, commands and the save. Unique in the profile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Request")
	FName Id;

	/** Shown in the prompt ("Ask Arthur: A drink"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Request")
	FText DisplayName;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Request")
	TArray<TObjectPtr<UServiceTask>> Tasks;

	/** Times it can be served in the whole game (saved). -1 = always. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Request", meta = (ClampMin = "-1"))
	int32 MaxUses = -1;

	/** Seconds before it can be asked again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Request", meta = (ClampMin = "0.0"))
	float CooldownSeconds = 0.f;

	/** Using the automaton itself (not a button) offers the first available request that has this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Request")
	bool bOfferOnBody = true;

	/** Said when MaxUses is reached. Empty = game text Service.Line.Empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Request")
	TArray<FServiceLine> EmptyLines;
};

/** A weighted list of steps played when the automaton has nothing to do. */
USTRUCT(BlueprintType)
struct SERVICEAUTOMATA_API FServiceRoutine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Routine")
	TArray<TObjectPtr<UServiceTask>> Tasks;
};

/** The automaton's voice for the moments the plugin handles itself. Empty lists = silent. */
USTRUCT(BlueprintType)
struct SERVICEAUTOMATA_API FServiceVoice
{
	GENERATED_BODY()

	/** Said when a request starts (unless its first step is a line). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TArray<FServiceLine> Acknowledge;

	/** Said when asked while serving someone. Empty = game text Service.Line.Busy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TArray<FServiceLine> Busy;

	/** Said now and then when the player is near and nothing happens. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TArray<FServiceLine> Idle;

	/** Said once the power is back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TArray<FServiceLine> Reboot;

	/** Said (stuttering) while it malfunctions, instead of serving. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TArray<FServiceLine> Malfunction;
};
