#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "CrewVoicesTypes.generated.h"

class USoundBase;

/** Special speakers of a line (FCrewVoiceLine::Speaker). */
namespace CrewVoiceSpeakers
{
	/** The character the player controls. Never the one they start the game with, who stays silent. */
	inline const FName Listener(TEXT("Listener"));
	/** The one the event is about. */
	inline const FName Subject(TEXT("Subject"));
}

/** Who the player is right now, for lines that say "sir" to one and "mate" to the others. */
UENUM(BlueprintType)
enum class ECrewVoiceListener : uint8
{
	Anyone,
	/** The character the game starts with. */
	Starter,
	/** Another member of the crew, taken over on the way. */
	Crew
};

/** Where the player is. Unknown = nobody told the plugin (no bridge, no home volume in the level). */
UENUM(BlueprintType)
enum class ECrewVoicePlace : uint8
{
	Unknown,
	Home,
	Away
};

/** Someone who can talk, as the provider sees them. */
USTRUCT(BlueprintType)
struct CREWVOICES_API FCrewVoiceMember
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Crew Voices")
	FName Id;

	/** 0 = calm, 1 = breaking. */
	UPROPERTY(BlueprintReadWrite, Category = "Crew Voices")
	float Stress01 = 0.f;

	/** At home, awake, able to pick up the microphone. */
	UPROPERTY(BlueprintReadWrite, Category = "Crew Voices")
	bool bAtMicrophone = true;
};

/** One character of the book. */
USTRUCT(BlueprintType)
struct CREWVOICES_API FCrewVoiceCharacter
{
	GENERATED_BODY()

	/** Same id as the crew system (Dispatch agent id). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	FName Id;

	/** How the others call them ("Mara"): the {Subject} and {Listener} of the lines. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	FText ShortName;

	/** Not a crew member: always there, never stressed (the ship's computer). Says only the lines written for it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	bool bAlwaysThere = false;

	/** The one to write for: age, way of talking, what they never say. Not read by the game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character", meta = (MultiLine = true))
	FString Direction;
};

USTRUCT(BlueprintType)
struct CREWVOICES_API FCrewVoiceLine
{
	GENERATED_BODY()

	/** A character id, Listener, Subject, or None = anyone at the microphone who has not spoken yet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	FName Speaker;

	/** {Subject}, {Listener}, and the words the caller gives ({Zone}, {Resource}...). A line whose word is
	 *  missing is never picked. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line", meta = (MultiLine = true))
	FText Text;

	/** Recorded voice. Empty = subtitle only. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	TSoftObjectPtr<USoundBase> Voice;
};

/** Something that can be said in a situation: one line, or a short exchange. */
USTRUCT(BlueprintType)
struct CREWVOICES_API FCrewVoiceEntry
{
	GENERATED_BODY()

	/** Unique and stable: what was said is remembered by it, recorded files are named after it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entry")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entry")
	FName Situation;

	/** Only about these (mission, zone, shortcut, creature...): all of them. Preferred to the lines about nothing special. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entry")
	FGameplayTagContainer About;

	/** Only when the event is about this character. None = anyone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entry")
	FName Subject;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entry")
	ECrewVoiceListener Listener = ECrewVoiceListener::Anyone;

	/** Only when the player controls this character. None = no matter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entry")
	FName ListenerId;

	/** Stress the first speaker must have: what one says when calm, tense, breaking. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entry", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinStress01 = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entry", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MaxStress01 = 1.f;

	/** From the Nth time this situation happens about the same thing ("here again"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entry", meta = (ClampMin = "1"))
	int32 FromTime = 1;

	/** Said once per game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entry")
	bool bOnce = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entry", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	/** In order. The exchange needs all its speakers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entry", meta = (TitleProperty = "Text"))
	TArray<FCrewVoiceLine> Lines;
};

/** An event of the event bus that makes the crew talk. */
USTRUCT(BlueprintType)
struct CREWVOICES_API FCrewVoiceTrigger
{
	GENERATED_BODY()

	/** Its Name gives the subject, its Additional Tags what it is about. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger")
	FGameplayTag Event;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger")
	FName Situation;

	/** Where the player must be. Unknown = anywhere. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger")
	ECrewVoicePlace Place = ECrewVoicePlace::Unknown;

	/** 0 = nobody talks, the event is only counted. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Chance = 1.f;

	/** The first time in the game is certain: what the crew says then often teaches something. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger")
	bool bFirstIsCertain = false;

	/** At least this long between two reactions to this situation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger", meta = (ClampMin = "0.0", Units = "s"))
	float CooldownSeconds = 0.f;

	/** Time to realise. Also leaves the first word to the lines of the system that sent the event. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger", meta = (ClampMin = "0.0", Units = "s"))
	float DelaySeconds = 3.f;

	/** 0 chatter, 50 mission, 100 alarm. Below the book's Chatter Below, the book's silences apply. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger")
	int32 Priority = 35;
};

/** An event that makes everyone hold their breath: no chatter for a while. */
USTRUCT(BlueprintType)
struct CREWVOICES_API FCrewVoiceHush
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hush")
	FGameplayTag Event;

	/** 0 = the hush is over. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hush", meta = (ClampMin = "0.0", Units = "s"))
	float Seconds = 25.f;
};

/** What a caller knows about the moment. */
USTRUCT(BlueprintType)
struct CREWVOICES_API FCrewVoiceRequest
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Crew Voices")
	FName Situation;

	UPROPERTY(BlueprintReadWrite, Category = "Crew Voices")
	FGameplayTagContainer About;

	/** The character it is about. */
	UPROPERTY(BlueprintReadWrite, Category = "Crew Voices")
	FName Subject;

	/** Only this character may open, wherever they are (a team out there calls in). None = anyone at the microphone. */
	UPROPERTY(BlueprintReadWrite, Category = "Crew Voices")
	FName Speaker;

	/** Values of the {words} of the lines. */
	UPROPERTY(BlueprintReadWrite, Category = "Crew Voices")
	TMap<FName, FText> Words;

	/** Only single lines, for a caller that shows one. */
	UPROPERTY(BlueprintReadWrite, Category = "Crew Voices")
	bool bSingleLine = false;

	UPROPERTY(BlueprintReadWrite, Category = "Crew Voices")
	int32 Priority = 35;
};

/** A line ready to be heard. */
USTRUCT(BlueprintType)
struct CREWVOICES_API FCrewSpokenLine
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Crew Voices")
	FName Speaker;

	UPROPERTY(BlueprintReadOnly, Category = "Crew Voices")
	FText SpeakerName;

	UPROPERTY(BlueprintReadOnly, Category = "Crew Voices")
	FText Text;

	UPROPERTY(BlueprintReadOnly, Category = "Crew Voices")
	TSoftObjectPtr<USoundBase> Voice;

	UPROPERTY(BlueprintReadOnly, Category = "Crew Voices")
	int32 Priority = 35;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UCrewVoicesCast : public UInterface
{
	GENERATED_BODY()
};

/**
 * Who is there, as a crew system knows it. Implemented by a bridge and given to
 * UCrewVoicesSubsystem::SetCastProvider. Without one, every character of the book is at the microphone.
 */
class CREWVOICES_API ICrewVoicesCast
{
	GENERATED_BODY()

public:
	/** The crew alive and reachable, at home or out. */
	virtual TArray<FCrewVoiceMember> GetCrewCast() const = 0;
};
