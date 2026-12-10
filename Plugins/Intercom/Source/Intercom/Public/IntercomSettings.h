#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "IntercomTypes.h"
#include "IntercomSettings.generated.h"

class USoundBase;
class USoundEffectSourcePresetChain;

/**
 * Project Settings > Game > Intercom.
 *
 * How a fake voice gives itself away is set here, so a game tunes how hard it is to tell:
 *  - it only replays lines it heard: an off-topic answer, a place that is not the calling station;
 *  - no LineBedSound under it (breath, room tone): dead silence between the words;
 *  - its voice goes through ImpostorEffectChain (a light metallic echo) at ImpostorPitch.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Intercom"))
class INTERCOM_API UIntercomSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UIntercomSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	// ---------- Calls ----------

	/** Seconds a call rings before it gives up this attempt. */
	UPROPERTY(Config, EditAnywhere, Category = "Calls", meta = (ClampMin = "3.0"))
	float RingSeconds = 20.f;

	/** Rings before the call is missed (a request can override it). */
	UPROPERTY(Config, EditAnywhere, Category = "Calls", meta = (ClampMin = "1"))
	int32 Attempts = 3;

	/** Seconds between two rings of the same call (random in [X, Y]). */
	UPROPERTY(Config, EditAnywhere, Category = "Calls")
	FVector2D RetryDelay = FVector2D(40.f, 90.f);

	/** Pause before the caller answers a question (it is far, it is scared). */
	UPROPERTY(Config, EditAnywhere, Category = "Calls", meta = (ClampMin = "0.0"))
	float AnswerDelay = 1.2f;

	/** Seconds the caller waits on a silent line before hanging up (0 = never). */
	UPROPERTY(Config, EditAnywhere, Category = "Calls", meta = (ClampMin = "0.0"))
	float IdleHangUpSeconds = 45.f;

	/** The console's questions. Empty = Where are you? / Who is with you? / Personal question. */
	UPROPERTY(Config, EditAnywhere, Category = "Calls", meta = (TitleProperty = "Question"))
	TArray<FIntercomQuestion> Questions;

	// ---------- Sounds ----------

	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TSoftObjectPtr<USoundBase> RingSound;

	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TSoftObjectPtr<USoundBase> PickUpSound;

	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TSoftObjectPtr<USoundBase> HangUpSound;

	/** Looping bed under a real caller: breathing, room tone, line hiss. Never under an impostor. */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TSoftObjectPtr<USoundBase> LineBedSound;

	// ---------- Impostors ----------

	/** Source effects on an impostor's voice (a light metallic echo). Optional. */
	UPROPERTY(Config, EditAnywhere, Category = "Impostors")
	TSoftObjectPtr<USoundEffectSourcePresetChain> ImpostorEffectChain;

	UPROPERTY(Config, EditAnywhere, Category = "Impostors", meta = (ClampMin = "0.5", ClampMax = "1.5"))
	float ImpostorPitch = 0.97f;

	/** At most this share of the calls placed so far are impostors (never systematic). */
	UPROPERTY(Config, EditAnywhere, Category = "Impostors", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MaxImpostorShare = 0.34f;

	/** Seconds between two impostor calls, at least. */
	UPROPERTY(Config, EditAnywhere, Category = "Impostors", meta = (ClampMin = "0.0"))
	float MinSecondsBetweenImpostors = 300.f;

	/** Real calls the player must have heard before the first impostor (it needs voices to steal). */
	UPROPERTY(Config, EditAnywhere, Category = "Impostors", meta = (ClampMin = "0"))
	int32 RealCallsBeforeImpostors = 1;

	/** Lines remembered per voice (oldest forgotten). */
	UPROPERTY(Config, EditAnywhere, Category = "Impostors", meta = (ClampMin = "1"))
	int32 HeardLinesPerCaller = 8;

	// ---------- Debug ----------

	/** Subtitles as on-screen debug text until a widget listens to UIntercomSubsystem::OnLineSpoken. */
	UPROPERTY(Config, EditAnywhere, Category = "Debug")
	bool bDebugSubtitles = true;

	/** The questions to offer (settings, or the three defaults). */
	TArray<FIntercomQuestion> GetQuestions() const;

	/** Button label of a question. */
	static FText GetQuestionLabel(const FIntercomQuestion& Question);
};
