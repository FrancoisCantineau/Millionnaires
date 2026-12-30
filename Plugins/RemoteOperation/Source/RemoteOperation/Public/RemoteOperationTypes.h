#pragma once

#include "CoreMinimal.h"
#include "RemoteOperationTypes.generated.h"

/** Where a machine stands. */
UENUM(BlueprintType)
enum class ERemoteMachineState : uint8
{
	/** Waiting (docked or out somewhere): can be linked if a port reaches it and its battery is not empty. */
	Idle,
	/** Someone is driving it. */
	Linked,
	/** Battery dead away from home: it does not answer any more, someone has to fetch it by hand. */
	Lost,
	/** Integrity at 0: needs a repair before anything else. */
	Destroyed
};

/** What a machine needs to come back as it was (its position is the pawn's business). */
USTRUCT(BlueprintType)
struct REMOTEOPERATION_API FRemoteMachineSaveData
{
	GENERATED_BODY()

	/** Linked is never written: nobody holds the controller after a load. */
	UPROPERTY(SaveGame)
	ERemoteMachineState State = ERemoteMachineState::Idle;

	/** 0..1. */
	UPROPERTY(SaveGame)
	float Battery = 1.0f;

	UPROPERTY(SaveGame)
	float Integrity = 0.0f;

	UPROPERTY(SaveGame)
	FTransform Dock = FTransform::Identity;
};

/** What the operator looks at while driving. */
UENUM(BlueprintType)
enum class ERemoteView : uint8
{
	/** Leaning on the port's screen: the machine's camera, look input turns the machine's camera. */
	Screen,
	/** Looking up at the room for real, controller still in hand: look input moves the head. */
	Direct
};

/** Why a link ended. */
UENUM(BlueprintType)
enum class ERemoteUnlinkReason : uint8
{
	Player,
	BodyHit,
	SignalLost,
	BatteryEmpty,
	MachineDestroyed,
	Switched,
	Forced
};

/** Look of the video feed drawn on screens. */
USTRUCT(BlueprintType)
struct REMOTEOPERATION_API FRemoteFeedStyle
{
	GENERATED_BODY()

	/** Feed resolution (pixels). Low on purpose. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feed", meta = (ClampMin = "64"))
	int32 Width = 640;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feed", meta = (ClampMin = "48"))
	int32 Height = 480;

	/** Refresh rate of the screen (a choppy feed is part of the look). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feed", meta = (ClampMin = "1", ClampMax = "60"))
	float FramesPerSecond = 18.0f;

	/** Colour the camera picture is multiplied by. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feed")
	FLinearColor Tint = FLinearColor(0.72f, 0.95f, 0.78f, 1.0f);

	/** Colour of the on-screen display (texts, bars, marks). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feed")
	FLinearColor OsdColor = FLinearColor(0.55f, 1.0f, 0.6f, 1.0f);

	/** Colour of warnings (low battery, weak signal, marks). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feed")
	FLinearColor WarningColor = FLinearColor(1.0f, 0.35f, 0.2f, 1.0f);

	/** Pixels between two scanlines (0 = none). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feed", meta = (ClampMin = "0"))
	int32 ScanlineSpacing = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feed", meta = (ClampMin = "0", ClampMax = "1"))
	float ScanlineOpacity = 0.25f;

	/** Static even with a perfect signal (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feed", meta = (ClampMin = "0", ClampMax = "1"))
	float BaseStatic = 0.06f;

	/** Text size multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feed", meta = (ClampMin = "0.25"))
	float TextScale = 1.0f;
};

/** Something a scan marked, shown on feeds until it expires. */
USTRUCT(BlueprintType)
struct REMOTEOPERATION_API FRemoteMark
{
	GENERATED_BODY()

	UPROPERTY()
	TWeakObjectPtr<AActor> Actor;

	/** World time (s) the mark disappears. */
	UPROPERTY(BlueprintReadOnly, Category = "Mark")
	double ExpiresAt = 0.0;

	/** True if the actor looked like a threat (a pawn that is not a player). */
	UPROPERTY(BlueprintReadOnly, Category = "Mark")
	bool bThreat = false;
};
