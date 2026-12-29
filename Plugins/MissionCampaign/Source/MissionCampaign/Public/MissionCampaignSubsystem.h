#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MissionCampaignDefinition.h"
#include "MissionRunSubsystem.h"
#include "MissionCampaignSubsystem.generated.h"

struct FEventContext;

UENUM(BlueprintType)
enum class ECampaignNodeState : uint8
{
	/** What must happen before it has not happened. */
	Locked,
	/** Can open when its turn comes. */
	Waiting,
	/** The problem is there: on the dashboard, or the running mission. */
	Open,
	Ended
};

/** Where one node is. Times are ship clock seconds; in a save, seconds ago. */
USTRUCT(BlueprintType)
struct MISSIONCAMPAIGN_API FCampaignNodeStatus
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Campaign")
	FName Id;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Campaign")
	ECampaignNodeState State = ECampaignNodeState::Locked;

	/** Its last end (None = never ended). */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Campaign")
	ECampaignOutcome Outcome = ECampaignOutcome::None;

	/** When it entered State. For an open node: when the problem appeared. */
	UPROPERTY(SaveGame)
	double Since = 0.0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Campaign")
	int32 TimesOpened = 0;

	/** When a patched-up repair gives way. Only if bWillRelapse. */
	UPROPERTY(SaveGame)
	double RelapseTime = 0.0;

	/** When the respite ends. Only if bLastChance. */
	UPROPERTY(SaveGame)
	double LastChanceEnd = 0.0;

	UPROPERTY(SaveGame)
	bool bWillRelapse = false;

	/** Patched up without its parts this time. */
	UPROPERTY(SaveGame)
	bool bMakeshift = false;

	/** Everything is repaired: time no longer counts, only the way back is left. */
	UPROPERTY(SaveGame)
	bool bRepaired = false;

	UPROPERTY(SaveGame)
	bool bClosingSaid = false;

	UPROPERTY(SaveGame)
	bool bLastChance = false;

	/** Its mission was on the dashboard or running at least once since it opened. */
	UPROPERTY(SaveGame)
	bool bMissionSeen = false;

	// Not saved: settled again after a load.
	bool bLastRunFailed = false;
	/** Real seconds its mission has been missing. */
	float MissingFor = 0.f;
};

USTRUCT()
struct MISSIONCAMPAIGN_API FMissionCampaignSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	TSoftObjectPtr<UMissionCampaignDefinition> Campaign;

	UPROPERTY(SaveGame)
	TArray<FCampaignNodeStatus> Nodes;

	/** Seconds before the next problem (negative: due). */
	UPROPERTY(SaveGame)
	double NextOpenIn = 0.0;

	UPROPERTY(SaveGame)
	int32 Losses = 0;
};

/** A node opened, ended or came back. None = all of them may have changed (campaign stopped, save loaded). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCampaignNodeChanged, FName, NodeId, ECampaignNodeState, NewState);

/**
 * Chains the missions of a campaign (UMissionCampaignDefinition). Once per second, on the ship clock:
 * - opens the next problem when its turn comes: its effects start the incident, whose mission reaches the
 *   dashboard as any other (or the campaign offers the mission itself);
 * - a mission of the campaign that came another way (tutorial, random incident) counts as its node;
 * - watches the time left: a warning, a respite if the player is on the way, then the loss, whose
 *   effects stay, and whose aftermath opens another problem;
 * - a problem fixed by someone else (a Dispatch team) counts as fixed;
 * - a repair patched up without parts (Event.Repair.Makeshift on the event bus) gives way later.
 * It never ends the game: the ship gets worse, and there is always something left to do.
 * Console: campaign.status, campaign.start, campaign.open, campaign.lose, campaign.stop.
 */
UCLASS()
class MISSIONCAMPAIGN_API UMissionCampaignSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UMissionCampaignSubsystem* Get(const UObject* WorldContextObject);

	/** Starts a campaign from its beginning, in place of the current one. */
	UFUNCTION(BlueprintCallable, Category = "Mission|Campaign")
	void StartCampaign(UMissionCampaignDefinition* NewCampaign);

	/** The missions already there go on, without the campaign. */
	UFUNCTION(BlueprintCallable, Category = "Mission|Campaign")
	void StopCampaign();

	/** Opens a node now, whatever its conditions. False if unknown or already open. */
	UFUNCTION(BlueprintCallable, Category = "Mission|Campaign")
	bool OpenNode(FName NodeId);

	/** Too late for this open node. */
	UFUNCTION(BlueprintCallable, Category = "Mission|Campaign")
	bool LoseNode(FName NodeId);

	/** Holds the opening of new problems (a cutscene). The time of the open ones goes on. */
	UFUNCTION(BlueprintCallable, Category = "Mission|Campaign")
	void SetPaused(FName Reason, bool bPaused);

	UFUNCTION(BlueprintPure, Category = "Mission|Campaign")
	UMissionCampaignDefinition* GetCampaign() const { return Campaign; }

	UFUNCTION(BlueprintPure, Category = "Mission|Campaign")
	TArray<FCampaignNodeStatus> GetNodes() const { return Nodes; }

	UFUNCTION(BlueprintPure, Category = "Mission|Campaign")
	int32 GetOpenCount() const;

	/** Seconds left before an open node is lost, respite included. -1 if it has no limit or is not open. */
	UFUNCTION(BlueprintPure, Category = "Mission|Campaign")
	float GetTimeLeft(FName NodeId) const;

	/** Problems lost so far. */
	UFUNCTION(BlueprintPure, Category = "Mission|Campaign")
	int32 GetLosses() const { return Losses; }

	UPROPERTY(BlueprintAssignable, Category = "Mission|Campaign")
	FOnCampaignNodeChanged OnNodeChanged;

	FMissionCampaignSaveData GetSaveData() const;
	void RestoreSaveData(const FMissionCampaignSaveData& Data);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void TickCampaign();
	void LoadMissions();

	/** The mission of the node is on the dashboard or running. */
	bool IsMissionPresent(int32 Index) const;
	bool IsPlaced(int32 Index) const;
	bool AreLinksMet(int32 Index) const;
	bool IsAftermath(int32 Index) const;
	/** Lost, and something it caused is not fixed yet. */
	bool HasUnfixedAftermath(int32 Index) const;
	double GetWindow(int32 Index) const;
	double GetTimeLeftOf(int32 Index) const;

	void AdoptMissions();
	void UpdateOpenNode(int32 Index);
	void UpdateClosedNode(int32 Index);
	void OpenNext();

	void Open(int32 Index, bool bApplyEffects);
	void End(int32 Index, ECampaignOutcome Outcome);
	void Lose(int32 Index);

	void UpdateNote(int32 Index) const;
	void ApplyEffects(const TArray<TObjectPtr<UCampaignEffect>>& Effects) const;
	void PlayLine(int32 Index, const FMissionCue& Cue) const;
	void Publish(const FGameplayTag& EventTag, int32 Index) const;

	void HandleMakeshift(const FEventContext& Context);

	UFUNCTION()
	void HandleMissionStateChanged(UMissionDefinition* Mission, EMissionRunState NewState);

	UFUNCTION()
	void HandleClockRebased(double Delta);

	UMissionRunSubsystem* GetMissions() const;
	double Now() const;
	/** Next problem at Time, if that is sooner. */
	void OpenNoLaterThan(double Time);

	UPROPERTY()
	TObjectPtr<UMissionCampaignDefinition> Campaign = nullptr;

	/** Same indexes as Campaign->Nodes. */
	UPROPERTY()
	TArray<FCampaignNodeStatus> Nodes;

	/** Loaded missions, same indexes. Null = none. */
	UPROPERTY()
	TArray<TObjectPtr<UMissionDefinition>> Missions;

	double NextOpenTime = 0.0;
	int32 Losses = 0;
	TSet<FName> PauseReasons;
	FTimerHandle TickHandle;
	FDelegateHandle MakeshiftHandle;
};
