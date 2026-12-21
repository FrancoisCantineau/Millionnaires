#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "MetroSettings.generated.h"

class UMetroNetworkDefinition;
class USoundBase;

/**
 * Project Settings > Game > Metro.
 * Texts said by the network are game texts (GameText::Get), keys listed in the plugin README.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Metro"))
class METRO_API UMetroSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** The network of the game. Empty = placed lines run on their own, as before. */
	UPROPERTY(Config, EditAnywhere, Category = "Network")
	TSoftObjectPtr<UMetroNetworkDefinition> Network;

	// ---------- Breakdowns ----------

	/** Multiplies every train's breakdown chance (0 = trains never break down by themselves). */
	UPROPERTY(Config, EditAnywhere, Category = "Breakdowns", meta = (ClampMin = "0.0"))
	float BreakdownChanceMultiplier = 1.f;

	/** Seconds of work, on site, to repair a broken train (the repair panel on the train). */
	UPROPERTY(Config, EditAnywhere, Category = "Breakdowns", meta = (ClampMin = "1.0"))
	float TrainRepairSeconds = 12.f;

	/** The repairer must stay this close to the panel, in cm, or the repair pauses. */
	UPROPERTY(Config, EditAnywhere, Category = "Breakdowns", meta = (ClampMin = "50.0"))
	float RepairReach = 250.f;

	/** Loudness of the repair (AI hearing, 0 = silent), every RepairNoiseInterval seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Breakdowns", meta = (ClampMin = "0.0"))
	float RepairNoiseLoudness = 1.f;

	UPROPERTY(Config, EditAnywhere, Category = "Breakdowns", meta = (ClampMin = "0.2"))
	float RepairNoiseInterval = 1.5f;

	/** Loudness of a train's emergency braking (screech heard by the AI, 0 = silent). */
	UPROPERTY(Config, EditAnywhere, Category = "Breakdowns", meta = (ClampMin = "0.0"))
	float EmergencyBrakeNoiseLoudness = 2.f;

	UPROPERTY(Config, EditAnywhere, Category = "Breakdowns")
	TSoftObjectPtr<USoundBase> RepairLoopSound;

	UPROPERTY(Config, EditAnywhere, Category = "Breakdowns")
	TSoftObjectPtr<USoundBase> RepairDoneSound;

	// ---------- Announcements ----------

	/** The network speaks by itself (station back, track cut, breakdown, branch open). */
	UPROPERTY(Config, EditAnywhere, Category = "Announcements")
	bool bAutomaticAnnouncements = true;

	/** Arrival line ("{Line}: {Station}.") said on the platform when a train stops. */
	UPROPERTY(Config, EditAnywhere, Category = "Announcements")
	bool bAnnounceArrivals = true;

	/** Default chime before an announcement (a station's own chime wins). */
	UPROPERTY(Config, EditAnywhere, Category = "Announcements")
	TSoftObjectPtr<USoundBase> DefaultChime;

	/** Each announcement is also published with this tag (e.g. a game's own "speaker broadcast"
	 *  event, Payload = voice). Empty = Event.Metro.Announcement only. */
	UPROPERTY(Config, EditAnywhere, Category = "Announcements")
	FGameplayTag AnnouncementMirrorTag;

	// ---------- Unlocks ----------

	/** Bus events that unlock branches too: their AdditionalTags are matched against the segments'
	 *  Branch Tags (e.g. a shortcut system's Event.Shortcut.Unlocked). */
	UPROPERTY(Config, EditAnywhere, Category = "Unlocks")
	TArray<FGameplayTag> UnlockEventTags;
};
