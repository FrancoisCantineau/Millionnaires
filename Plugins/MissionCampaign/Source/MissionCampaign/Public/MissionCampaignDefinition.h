#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MissionDefinition.h"
#include "MissionCampaignDefinition.generated.h"

/**
 * What a mission does to the ship when it opens, succeeds or is lost. The campaign knows none: bridges
 * bring them (start an incident, empty a stock...). A class whose plugin is disabled is simply skipped.
 */
UCLASS(Abstract, EditInlineNew, DefaultToInstanced, CollapseCategories)
class MISSIONCAMPAIGN_API UCampaignEffect : public UObject
{
	GENERATED_BODY()

public:
	virtual void Apply(UWorld& InWorld) const {}
};

/** How a problem of the campaign ended. */
UENUM(BlueprintType)
enum class ECampaignOutcome : uint8
{
	/** Not yet (or, in a link: whatever the end). */
	None,
	/** Fixed, by the player or by someone else. */
	Succeeded,
	/** Nobody went in time. */
	Lost
};

USTRUCT(BlueprintType)
struct MISSIONCAMPAIGN_API FCampaignLink
{
	GENERATED_BODY()

	/** Id of the other node. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Link")
	FName Node;

	/** How it must have ended. None = any end. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Link")
	ECampaignOutcome Outcome = ECampaignOutcome::None;
};

/** One problem of the campaign: a mission, when it comes, how long it can wait, what it costs. */
USTRUCT(BlueprintType)
struct MISSIONCAMPAIGN_API FCampaignNode
{
	GENERATED_BODY()

	/** Unique in the campaign. Kept in saves: do not rename it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node")
	TSoftObjectPtr<UMissionDefinition> Mission;

	/** How far into the ship it takes the player. The nearest problems open first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node", meta = (ClampMin = "0"))
	int32 Depth = 1;

	/** All of these must have ended first. A link that asks for Lost makes it the aftermath of that node:
	 *  it opens soon after the loss, and again after each loss. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node|When")
	TArray<FCampaignLink> After;

	/** Seconds to wait once the links are met, at least. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node|When", meta = (ClampMin = "0.0", Units = "s"))
	float DelaySeconds = 0.f;

	/** Comes back this long after its end (0 = once only). A lost one waits for its aftermath to be fixed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node|When", meta = (ClampMin = "0.0", Units = "s"))
	float RepeatAfterSeconds = 0.f;

	/** Seconds of ship clock before it is lost. 0 = it waits for ever. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node|Time", meta = (ClampMin = "0.0", Units = "s"))
	float WindowSeconds = 0.f;

	/** What is lost, shown on the dashboard ("Without it, the fresh food spoils"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node|Time", meta = (MultiLine = true))
	FText Stake;

	/** Said when little time is left, when it is over but the player is on the way, when it is lost, and
	 *  when a patched-up repair gives way. Their Trigger is ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node|Lines")
	FMissionCue ClosingCue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node|Lines")
	FMissionCue LastChanceCue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node|Lines")
	FMissionCue LostCue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node|Lines")
	FMissionCue RelapseCue;

	/** When the campaign opens it (not when the problem came by itself). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Node|Effects")
	TArray<TObjectPtr<UCampaignEffect>> OpenedEffects;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Node|Effects")
	TArray<TObjectPtr<UCampaignEffect>> SucceededEffects;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Node|Effects")
	TArray<TObjectPtr<UCampaignEffect>> LostEffects;
};

/**
 * A whole campaign: the problems of the ship and their pace. Times are seconds of the ship clock.
 * Right click > Miscellaneous > Data Asset > MissionCampaignDefinition.
 */
UCLASS(BlueprintType)
class MISSIONCAMPAIGN_API UMissionCampaignDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Campaign", meta = (TitleProperty = "Id"))
	TArray<FCampaignNode> Nodes;

	/** No problem before this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace", meta = (ClampMin = "0.0", Units = "s"))
	float FirstDelaySeconds = 60.f;

	/** Time to breathe after a problem ends, picked between X and Y. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace")
	FVector2D BreathSeconds = FVector2D(120.0, 240.0);

	/** A new problem comes this long after the last one, even if nothing is fixed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace", meta = (ClampMin = "10.0", Units = "s"))
	float IntervalSeconds = 540.f;

	/** Each problem lost shortens that time (0.9 = by a tenth), down to Min Interval Seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float IntervalFactorPerLoss = 0.92f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace", meta = (ClampMin = "10.0", Units = "s"))
	float MinIntervalSeconds = 300.f;

	/** Problems open at once, at most. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace", meta = (ClampMin = "1"))
	int32 MaxOpen = 2;

	/** The aftermath of a lost problem comes this soon after it. Also the least time between the end of a
	 *  problem and the next one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace", meta = (ClampMin = "0.0", Units = "s"))
	float AftermathSeconds = 45.f;

	/** The warning comes when this share of the window is left. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ClosingShare = 0.35f;

	/** Respite given once when the window closes on a player, or a team, already on the way. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time", meta = (ClampMin = "0.0", Units = "s"))
	float LastChanceSeconds = 120.f;

	/** Each return of a problem leaves less time (0.9 = a tenth less), down to Min Window Share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float WindowFactorPerReturn = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float MinWindowShare = 0.6f;

	/** A patched-up repair holds between X and Y seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	FVector2D MakeshiftHoldSeconds = FVector2D(600.0, 900.0);

	int32 FindNode(FName Id) const { return Nodes.IndexOfByPredicate([Id](const FCampaignNode& Node) { return Node.Id == Id; }); }

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("MissionCampaignDefinition"), GetFName());
	}
};
