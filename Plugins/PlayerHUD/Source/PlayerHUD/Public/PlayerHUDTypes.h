#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDTypes.generated.h"

class UTexture2D;

/** When an element of the HUD is on screen. */
UENUM(BlueprintType)
enum class EHUDVisibility : uint8
{
	/** When it changes, when something is wrong, or when the player asks (check key). */
	Auto,
	Always,
	Never
};

UENUM(BlueprintType)
enum class EHUDAlert : uint8
{
	Normal,
	Low,
	Critical
};

/** Bottom left = the body, bottom right = what the hands hold. */
UENUM(BlueprintType)
enum class EHUDSide : uint8
{
	Body,
	Gear
};

/** Ids of the elements that are not gauges (a gauge has its own id), for visibility modes. */
namespace HUDElement
{
	extern PLAYERHUD_API const FName Weapon;
	extern PLAYERHUD_API const FName Objective;
	/** The interaction prompt and the bars of work in progress. */
	extern PLAYERHUD_API const FName Prompt;
	extern PLAYERHUD_API const FName Notices;
	/** The last radio lines. */
	extern PLAYERHUD_API const FName Radio;
	/** Dark red edges of the screen when hurt. */
	extern PLAYERHUD_API const FName Hurt;
}

/** A thin bar: health, hunger, battery... */
USTRUCT(BlueprintType)
struct PLAYERHUD_API FHUDGauge
{
	GENERATED_BODY()

	/** Also its id for the visibility modes ("Health"). Required. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Label;

	/** 0..1 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	float Ratio = 1.f;

	/** A word next to the bar ("Wounded"). Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Value;

	/** Low and Critical colour it and keep it on screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	EHUDAlert Alert = EHUDAlert::Normal;

	/** The alert only colours it (a lamp that is off can wait). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	bool bQuiet = false;

	/** In use (lamp on). Changing it brings the gauge up; off = dimmed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	bool bActive = true;

	/** How much it must fall to come up by itself. A small value suits health, a large one a battery. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	float WakeStep = 0.01f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	EHUDSide Side = EHUDSide::Body;

	/** Smaller = closer to the bottom of the screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	int32 Order = 0;
};

/** What the hands hold. */
USTRUCT(BlueprintType)
struct PLAYERHUD_API FHUDWeapon
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Name;

	/** Rounds in the weapon. Empty for a melee weapon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Ammo;

	/** Rounds left in the bag. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Reserve;

	/** Thin bar under the name, 0..1. Negative = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	float Condition = -1.f;

	/** "Worn", "Jammed"... Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Status;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	EHUDAlert Alert = EHUDAlert::Normal;
};

USTRUCT(BlueprintType)
struct PLAYERHUD_API FHUDObjectiveLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	bool bDone = false;
};

/** What the player is doing out there. */
USTRUCT(BlueprintType)
struct PLAYERHUD_API FHUDObjective
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Title;

	/** How urgent it is, next to the title ("Little time left"). Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Status;

	/** Colour of the status. It does not keep the objective on screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	EHUDAlert Alert = EHUDAlert::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	TArray<FHUDObjectiveLine> Lines;

	/** Smaller, under the lines (parts to bring...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	TArray<FText> Details;
};

/** What the player can do with what they look at. */
USTRUCT(BlueprintType)
struct PLAYERHUD_API FHUDPrompt
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Text;

	/** Key to press ("E"). Empty = no key box. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Key;

	/** Picture of the key, shown instead of its name. Whoever gives it keeps it loaded. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	TObjectPtr<UTexture2D> KeyIcon;
};

/** Work in progress (a repair...), under the prompt. */
USTRUCT(BlueprintType)
struct PLAYERHUD_API FHUDProgress
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Label;

	/** 0..1 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	float Ratio = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	EHUDAlert Alert = EHUDAlert::Normal;
};

/** A line at the top of the screen for a while. */
USTRUCT(BlueprintType)
struct PLAYERHUD_API FHUDNotice
{
	GENERATED_BODY()

	/** Showing another one with the same id replaces it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	EHUDAlert Alert = EHUDAlert::Normal;
};

/** One line of the radio log. */
USTRUCT(BlueprintType)
struct PLAYERHUD_API FHUDRadioLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Speaker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FLinearColor SpeakerColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText Text;
};
