#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "IntercomTypes.generated.h"

class AIntercomStation;
class USoundBase;

/** A spoken line on the intercom: voice + subtitle. */
USTRUCT(BlueprintType)
struct INTERCOM_API FIntercomLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	TObjectPtr<USoundBase> Voice = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom", meta = (MultiLine = true))
	FText Subtitle;

	bool IsEmpty() const { return Voice == nullptr && Subtitle.IsEmpty(); }
};

UENUM(BlueprintType)
enum class EIntercomCallState : uint8
{
	/** Ringing at the consoles. */
	Ringing,
	/** Stopped ringing, will ring again (next attempt). */
	Waiting,
	/** The player picked up. */
	Connected,
	/** Over: hung up by either side. */
	Ended,
	/** Over: nobody answered any attempt. */
	Missed
};

/** What a caller wants to say. Built by whoever places the call (a bridge, a creature, a script). */
USTRUCT(BlueprintType)
struct INTERCOM_API FIntercomCallRequest
{
	GENERATED_BODY()

	/** Who calls (same id = same voice memory; a caller profile with this id gives the answers). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	FName CallerId;

	/** Empty = the caller profile's name, else the id. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	FText CallerName;

	/** The station the call comes from. Null = the station nearest to OriginLocation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	TObjectPtr<AIntercomStation> OriginStation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	FVector OriginLocation = FVector::ZeroVector;

	/** First thing said once the player picks up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	FIntercomLine Opening;

	/** Answers per question (Intercom.Question.*); merged over the caller profile's. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom", meta = (Categories = "Intercom.Question"))
	TMap<FGameplayTag, FIntercomLine> Answers;

	/** Rings before the call is missed (0 = the settings' value). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom", meta = (ClampMin = "0"))
	int32 Attempts = 0;

	/** Part of a scenario: rings at once, whatever else is going on (else UGameplayBeatSubsystem may ask it to wait). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	bool bRingsNow = false;

	/** Opaque, passed on the bus (e.g. the crewmate actor behind the call). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	TObjectPtr<UObject> Payload = nullptr;

	/** Not who it claims to be: only replays heard lines (see UIntercomSubsystem::MakeImpostorRequest). C++ only, so no UI can cheat. */
	UPROPERTY()
	bool bImpostor = false;
};

/** A call, live or over. */
USTRUCT(BlueprintType)
struct INTERCOM_API FIntercomCall
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Intercom")
	int32 CallId = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Intercom")
	FIntercomCallRequest Request;

	UPROPERTY(BlueprintReadOnly, Category = "Intercom")
	EIntercomCallState State = EIntercomCallState::Ringing;

	/** 1 for the first ring. */
	UPROPERTY(BlueprintReadOnly, Category = "Intercom")
	int32 Attempt = 1;

	/** The player picked it up at some point. */
	UPROPERTY(BlueprintReadOnly, Category = "Intercom")
	bool bAnswered = false;

	/** Questions already asked on this call. */
	UPROPERTY(BlueprintReadOnly, Category = "Intercom")
	FGameplayTagContainer Asked;

	/** Subsystem time when the current state ends (ring or wait). */
	double StateEndsAt = 0.0;
	/** Subsystem time the call ended (kept a short while for listeners). */
	double EndedAt = -1.0;

	bool IsImpostor() const { return Request.bImpostor; }
	bool IsLive() const { return State == EIntercomCallState::Ringing || State == EIntercomCallState::Waiting || State == EIntercomCallState::Connected; }
};

/** One question the console offers. */
USTRUCT(BlueprintType)
struct INTERCOM_API FIntercomQuestion
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intercom", meta = (Categories = "Intercom.Question"))
	FGameplayTag Question;

	/** What the button says. Empty = game text "Intercom.Question.<last word of the tag>". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intercom")
	FText Label;
};
