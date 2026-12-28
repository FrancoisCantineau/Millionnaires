#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SoundReactionTypes.generated.h"

class UReverbEffect;
class USoundAttenuation;
class USoundBase;

/** One or several variations of a sound (picked at random, never twice in a row). */
USTRUCT(BlueprintType)
struct SOUNDREACTIONS_API FSoundVariations
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TArray<TObjectPtr<USoundBase>> Sounds;

	/** Volume, random in [X, Y]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	FVector2D Volume = FVector2D(0.9f, 1.f);

	/** Pitch, random in [X, Y]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	FVector2D Pitch = FVector2D(0.95f, 1.05f);

	/** Empty = the attenuation of the sound asset itself. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TObjectPtr<USoundAttenuation> Attenuation = nullptr;

	bool IsEmpty() const { return Sounds.Num() == 0; }
};

// ---- Events -----------------------------------------------------------------------------------

/** Where the sound of an event is played. */
UENUM(BlueprintType)
enum class ESoundReactionPlacement : uint8
{
	/** Where the event happened (its Location, or its Sender). */
	AtEvent,
	/** Follows the event's Sender. */
	OnSender,
	/** In the player's ears, 2D. */
	Listener,
	/** Far away around the listener, in a random direction: something happened elsewhere. */
	Distant
};

/** "When this event is published on the bus, play this." */
USTRUCT(BlueprintType)
struct SOUNDREACTIONS_API FSoundEventReaction
{
	GENERATED_BODY()

	/** For the console (sounds.debug, sounds.play, sounds.mute). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	FGameplayTag EventTag;

	/** Also react to the child tags of EventTag. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	bool bIncludeChildTags = false;

	/** The event must carry all these tags (AdditionalTags). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	FGameplayTagContainer RequiredTags;

	/** Not when the Sender is of this class, or has a component of this class: it makes its own sounds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (AllowAbstract = "true"))
	TSoftClassPtr<UObject> ExceptClass;

	/** The event must carry this Name. None = any. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	FName RequiredName;

	/** Only events whose Magnitude is in [X, Y]. X = Y = 0: any. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	FVector2D RequiredMagnitude = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	FSoundVariations Sound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	ESoundReactionPlacement Placement = ESoundReactionPlacement::AtEvent;

	/** Events without a place (no Sender, no Location) are heard on the listener. Off: not heard. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	bool bListenerWhenNoPlace = false;

	/** Distance (cm) of Distant sounds, random in [X, Y]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	FVector2D DistantRange = FVector2D(2500.f, 4000.f);

	/** Magnitude giving the quietest (X) and the loudest (Y) sound. X = Y: volume not changed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	FVector2D MagnitudeToVolume = FVector2D::ZeroVector;

	/** Seconds between the event and the sound (a thunder after its flash). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.0"))
	float Delay = 0.f;

	/** Not again before (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.0"))
	float Cooldown = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Chance = 1.f;

	/** Further than this from the listener (cm), the sound is not even started. 0 = no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.0"))
	float MaxDistance = 8000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "1"))
	int32 MaxAtOnce = 3;
};

// ---- Voices -----------------------------------------------------------------------------------

UENUM(BlueprintType)
enum class ESoundValueKind : uint8
{
	/** Always 1. */
	Constant,
	/** Speed of the actor (cm/s), whatever moves it. */
	Speed,
	/** A Blueprint-callable function of the object without parameter, returning a number, a bool or an
	 *  enum ("GetGrowth", "IsBurning"). Found by name: no dependency on the other plugin. */
	Function
};

/** A number read on the actor, brought to 0..1. */
USTRUCT(BlueprintType)
struct SOUNDREACTIONS_API FSoundValueSource
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value")
	ESoundValueKind Kind = ESoundValueKind::Constant;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value")
	FName Function;

	/** X gives 0, Y gives 1. X above Y inverts ("silent while true": 1, 0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value")
	FVector2D Range = FVector2D(0.f, 1.f);
};

UENUM(BlueprintType)
enum class ESoundVoiceMode : uint8
{
	/** One looping sound (the asset must loop). */
	Loop,
	/** A one-shot now and then. */
	Interval,
	/** A one-shot every StrideLength covered on the ground: footsteps. */
	Stride
};

/** Footsteps on one kind of floor. */
USTRUCT(BlueprintType)
struct SOUNDREACTIONS_API FSoundSurfaceVariations
{
	GENERATED_BODY()

	/** Name given by the settings (physical surfaces, material keywords) or by the area. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	FName Surface;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	FSoundVariations Sound;
};

/** "Every actor of this class sounds like this": what is heard before it is seen. */
USTRUCT(BlueprintType)
struct SOUNDREACTIONS_API FSoundActorVoice
{
	GENERATED_BODY()

	/** For the console and for Voice Distances in the settings. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voice")
	FName Id;

	/** Actor class, or component class (every actor that has one). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voice", meta = (AllowAbstract = "true"))
	TSoftClassPtr<UObject> TargetClass;

	/** Not the actors of this class, or that have a component of this class: they have their own voice. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voice", meta = (AllowAbstract = "true"))
	TSoftClassPtr<UObject> ExceptClass;

	/** Only the pawn of the local player. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voice")
	bool bLocalPlayerOnly = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voice")
	ESoundVoiceMode Mode = ESoundVoiceMode::Loop;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voice")
	FSoundVariations Sound;

	/** Drives the volume, the pitch and the rhythm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value")
	FSoundValueSource Value;

	/** Silent while the value (0..1) is at or below this. Negative = never silent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value")
	float SilentBelow = 0.01f;

	/** Volume multiplier at value 0 (X) and 1 (Y). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value")
	FVector2D VolumeByValue = FVector2D(1.f, 1.f);

	/** Pitch multiplier at value 0 (X) and 1 (Y). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value")
	FVector2D PitchByValue = FVector2D(1.f, 1.f);

	/** Seconds between two sounds (Interval), random in [X, Y]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rhythm")
	FVector2D Interval = FVector2D(4.f, 9.f);

	/** The interval is multiplied by this at value 1 (0.5 = twice as often). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rhythm", meta = (ClampMin = "0.05"))
	float IntervalAtFullValue = 1.f;

	/** Centimetres between two steps at value 0 (X) and 1 (Y) (Stride). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rhythm")
	FVector2D StrideLength = FVector2D(150.f, 220.f);

	/** Steps on known floors; Sound is used on the others. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rhythm")
	TArray<FSoundSurfaceVariations> Surfaces;

	/** Played when the character lands (Stride), louder with the fall speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rhythm")
	FSoundVariations Landing;

	/** How far it is heard (cm). Replaces the falloff of the attenuation. 0 = the attenuation as it is.
	 *  Voice Distances in the settings override it without touching the asset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Range", meta = (ClampMin = "0.0"))
	float AudibleDistance = 0.f;

	/** Only the nearest ones are heard. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Range", meta = (ClampMin = "1"))
	int32 MaxAtOnce = 4;
};

// ---- Empty slots ------------------------------------------------------------------------------

/** "This sound property, left empty on a placed actor or a component, gets this sound." */
USTRUCT(BlueprintType)
struct SOUNDREACTIONS_API FSoundSlotDefault
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot", meta = (AllowAbstract = "true"))
	TSoftClassPtr<UObject> TargetClass;

	/** C++ name of a USoundBase property, or of an array of them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot")
	FName Property;

	/** One is picked per actor; an array property takes them all. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot")
	TArray<TObjectPtr<USoundBase>> Sounds;
};

// ---- Areas ------------------------------------------------------------------------------------

/** How a part of the world resounds. */
USTRUCT(BlueprintType)
struct SOUNDREACTIONS_API FSoundArea
{
	GENERATED_BODY()

	/** Area of the listener (given by a bridge or SetAreaResolver). The most precise tag wins. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Area")
	FGameplayTag Area;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Area")
	TObjectPtr<UReverbEffect> Reverb = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Area", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ReverbVolume = 0.5f;

	/** Floor of the area when nothing else says what it is made of. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Area")
	FName FloorSurface;
};
