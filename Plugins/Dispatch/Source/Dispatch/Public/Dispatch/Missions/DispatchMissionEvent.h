#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GameplayTagContainer.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "DispatchMissionEvent.generated.h"

class UDispatchSubsystem;
class UDispatchMissionEffect;
class UDispatchAgentProfile;

/** Everything an effect may need while it applies (C++ only). */
struct DISPATCH_API FDispatchEffectContext
{
	UDispatchSubsystem* Dispatch = nullptr;
	FGuid MissionId;
	/** Agents the event picked (one, or the whole team). */
	TArray<FName> TargetAgents;
	FRandomStream* Rng = nullptr;
	/** Stage the event happened in. */
	EDispatchStageFlags Stage = EDispatchStageFlags::Travel;
	/** Id of the event (log / once-per-mission). */
	FName EventId;

	float RandRange(float Min, float Max) const;
	float FRand() const;
};

/** Which agents an event hits. */
UENUM(BlueprintType)
enum class EDispatchEventTarget : uint8
{
	RandomAgent,
	/** Lowest health (the one who was already hurt). */
	WeakestAgent,
	/** Highest rating in the event's skill (the one who steps forward). */
	MostSkilledAgent,
	WholeTeam
};

/**
 * One consequence of an event (or of a mission outcome). Small, single-purpose classes picked in
 * the mission asset: hurt someone, stress the team, find something, delay, break a weapon...
 * New kinds = a new subclass (C++, or Blueprint through UDispatchEffect_Blueprint).
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class DISPATCH_API UDispatchMissionEffect : public UObject
{
	GENERATED_BODY()

public:
	virtual void Apply(FDispatchEffectContext& Context) const {}

	/** Line for the designer (shown in logs). */
	virtual FString Describe() const { return GetClass()->GetName(); }
};

/** Inputs of an event's chance formula, filled by the subsystem (internal, not reflected). */
struct FDispatchEventChanceInputs
{
	const FDispatchActiveMission* Mission = nullptr;
	float ZoneDanger01 = 0.f;
	float TeamCombatPower01 = 0.f;
	TFunction<float(EDispatchMissionSkill)> BestTeamSkill10;
	FGameplayTagContainer TeamTraits;
};

/**
 * Something that can happen during a mission: an encounter, a find, a breakdown, a voice on the
 * radio. Picked from the mission asset's event pool and rolled once per eligible stage.
 *   Chance = BaseChance + difficulty bar * ChancePerDifficultyPoint + zone danger * ChancePerZoneDanger
 *            - best team skill * ChanceReductionPerSkillPoint - team firepower * CombatChanceReduction (combat only)
 */
UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class DISPATCH_API UDispatchMissionEvent : public UObject
{
	GENERATED_BODY()

public:
	/** Unique in the mission asset (once-per-mission memory, logs). Empty = derived from the index. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	FName EventId;

	/** Stages it may happen in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event", meta = (Bitmask, BitmaskEnum = "/Script/Dispatch.EDispatchStageFlags"))
	int32 Stages = static_cast<int32>(EDispatchStageFlags::Travel | EDispatchStageFlags::Work | EDispatchStageFlags::Return);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	bool bOncePerMission = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chance", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BaseChance01 = 0.2f;

	/** Adds the offer's difficulty bar (0..10) to the chance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chance")
	bool bScalesWithDifficulty = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chance", meta = (EditCondition = "bScalesWithDifficulty"))
	EDispatchMissionDifficultyMetric DifficultyMetric = EDispatchMissionDifficultyMetric::MonsterChance;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chance", meta = (EditCondition = "bScalesWithDifficulty", ClampMin = "0.0", ClampMax = "0.2"))
	float ChancePerDifficultyPoint = 0.04f;

	/** Zone danger (0..1) times this is added. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chance", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ChancePerZoneDanger = 0.3f;

	/** A fight: the team's firepower lowers the chance and the weapons wear. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chance")
	bool bIsCombatEncounter = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chance", meta = (EditCondition = "bIsCombatEncounter", ClampMin = "0.0", ClampMax = "1.0"))
	float CombatChanceReduction = 0.4f;

	/** The best team member in this skill lowers the chance (a mechanic avoids the electrocution). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chance")
	bool bMitigatedBySkill = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chance", meta = (EditCondition = "bMitigatedBySkill"))
	EDispatchMissionSkill MitigatingSkill = EDispatchMissionSkill::Combat;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chance", meta = (EditCondition = "bMitigatedBySkill", ClampMin = "0.0", ClampMax = "0.1"))
	float ChanceReductionPerSkillPoint = 0.02f;

	/** Only in zones with all these traits (Zone.Trait.Dark...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conditions")
	FGameplayTagContainer RequiredZoneTraits;

	/** Never in zones with any of these traits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conditions")
	FGameplayTagContainer BlockedByZoneTraits;

	/** Only when a team member has one of these traits (Dispatch.Trait.Claustrophobic). Empty = anyone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conditions")
	FGameplayTagContainer RequiredAgentTraits;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conditions", meta = (ClampMin = "1"))
	int32 MinTeamSize = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
	EDispatchEventTarget Target = EDispatchEventTarget::RandomAgent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Effects")
	TArray<TObjectPtr<UDispatchMissionEffect>> Effects;

	/** One is picked and said by the target agent ({Agent}, {Zone}, {Resource}, {Amount}). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (TitleProperty = "Text"))
	TArray<FDispatchRadioLine> RadioLines;

	/** Dispatch.Log.Radio (normal) or Dispatch.Log.Alert (shown red, alarm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio")
	FGameplayTag LogKind;

	/** False when a condition fails (zone traits, team size, agent traits). */
	bool CanHappen(const FDispatchEventChanceInputs& Inputs) const;

	/** 0..1. */
	float ComputeChance(const FDispatchEventChanceInputs& Inputs) const;

	bool HappensInStage(EDispatchStageFlags Stage) const { return (Stages & static_cast<int32>(Stage)) != 0; }
};

// ---------------------------------------------------------------------------------------------
// Built-in effects

/** Hurts the target agents. At 0 health an agent goes missing or dies (settings). */
UCLASS(meta = (DisplayName = "Damage Agent"))
class DISPATCH_API UDispatchEffect_Damage : public UDispatchMissionEffect
{
	GENERATED_BODY()

public:
	/** Health lost (0..1), before toughness and armour. */
	UPROPERTY(EditAnywhere, Category = "Effect")
	FVector2D DamageRange = FVector2D(0.1f, 0.3f);

	/** Lasting condition added (Dispatch.Condition.Wounded.Leg...). */
	UPROPERTY(EditAnywhere, Category = "Effect")
	FGameplayTag Condition;

	UPROPERTY(EditAnywhere, Category = "Effect", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ConditionChance01 = 0.5f;

	/** Off = health never drops below 5 % from this effect. */
	UPROPERTY(EditAnywhere, Category = "Effect")
	bool bCanTakeDown = true;

	virtual void Apply(FDispatchEffectContext& Context) const override;
};

/** Raises (or lowers, negative) the stress of the target agents. */
UCLASS(meta = (DisplayName = "Stress"))
class DISPATCH_API UDispatchEffect_Stress : public UDispatchMissionEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Effect")
	FVector2D StressRange = FVector2D(0.1f, 0.2f);

	virtual void Apply(FDispatchEffectContext& Context) const override;
};

/** Makes the current stage longer (blocked corridor, detour). */
UCLASS(meta = (DisplayName = "Delay"))
class DISPATCH_API UDispatchEffect_Delay : public UDispatchMissionEffect
{
	GENERATED_BODY()

public:
	/** Seconds of dispatch time added. */
	UPROPERTY(EditAnywhere, Category = "Effect")
	FVector2D SecondsRange = FVector2D(10.f, 30.f);

	virtual void Apply(FDispatchEffectContext& Context) const override;
};

/** Changes the mission's success chance (found a shortcut +, lost the map -). */
UCLASS(meta = (DisplayName = "Success Modifier"))
class DISPATCH_API UDispatchEffect_SuccessModifier : public UDispatchMissionEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Effect", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float Delta01 = 0.1f;

	virtual void Apply(FDispatchEffectContext& Context) const override;
};

/** The team finds something and carries it back. */
UCLASS(meta = (DisplayName = "Find (Haul)"))
class DISPATCH_API UDispatchEffect_Find : public UDispatchMissionEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Effect")
	FDispatchRewardEntry Reward;

	/** Instead of Reward: something random from the target zone (zone service), Reward.AmountRange units. */
	UPROPERTY(EditAnywhere, Category = "Effect")
	bool bRandomFromZone = false;

	virtual void Apply(FDispatchEffectContext& Context) const override;
};

/** Wears the target agents' gear (a fight, a fall). Weapons only for combat. */
UCLASS(meta = (DisplayName = "Wear Gear"))
class DISPATCH_API UDispatchEffect_WearGear : public UDispatchMissionEffect
{
	GENERATED_BODY()

public:
	/** Use each gear's own WearPerEncounter instead of Wear01. */
	UPROPERTY(EditAnywhere, Category = "Effect")
	bool bUseGearEncounterWear = true;

	UPROPERTY(EditAnywhere, Category = "Effect", meta = (EditCondition = "!bUseGearEncounterWear", ClampMin = "0.0", ClampMax = "1.0"))
	float Wear01 = 0.1f;

	/** Only gear with firepower (weapons). */
	UPROPERTY(EditAnywhere, Category = "Effect")
	bool bWeaponsOnly = true;

	virtual void Apply(FDispatchEffectContext& Context) const override;
};

/** The team turns back (outcome becomes a failure if the work was not done). */
UCLASS(meta = (DisplayName = "Turn Back"))
class DISPATCH_API UDispatchEffect_TurnBack : public UDispatchMissionEffect
{
	GENERATED_BODY()

public:
	virtual void Apply(FDispatchEffectContext& Context) const override;
};

/** A target agent gets separated from the team and goes missing (no damage needed). */
UCLASS(meta = (DisplayName = "Lose Agent"))
class DISPATCH_API UDispatchEffect_LoseAgent : public UDispatchMissionEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Effect", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Chance01 = 1.f;

	/** Missing (can be found) or dead. */
	UPROPERTY(EditAnywhere, Category = "Effect")
	bool bDead = false;

	virtual void Apply(FDispatchEffectContext& Context) const override;
};

/** Changes what is known of the target zone's danger (creature sighted +, zone cleared -). */
UCLASS(meta = (DisplayName = "Report Zone Danger"))
class DISPATCH_API UDispatchEffect_ZoneDanger : public UDispatchMissionEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Effect", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float Delta01 = 0.15f;

	/** Source name of the modifier (same source replaces, so repeated sightings do not stack). */
	UPROPERTY(EditAnywhere, Category = "Effect")
	FName Source = TEXT("CrewReport");

	virtual void Apply(FDispatchEffectContext& Context) const override;
};

/** The team finds a new place (puts a zone on the map). */
UCLASS(meta = (DisplayName = "Discover Zone"))
class DISPATCH_API UDispatchEffect_DiscoverZone : public UDispatchMissionEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Effect", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	virtual void Apply(FDispatchEffectContext& Context) const override;
};

/** The team finds a survivor who joins the crew (a lost crewmate). */
UCLASS(meta = (DisplayName = "Recruit Survivor"))
class DISPATCH_API UDispatchEffect_RecruitSurvivor : public UDispatchMissionEffect
{
	GENERATED_BODY()

public:
	/** Picked among these profiles not yet in the crew. Empty = any known profile not recruited yet. */
	UPROPERTY(EditAnywhere, Category = "Effect")
	TArray<TSoftObjectPtr<UDispatchAgentProfile>> Candidates;

	/** The survivor may be a missing crew member: first one lost around here, else, with nobody new left to recruit, any. */
	UPROPERTY(EditAnywhere, Category = "Effect")
	bool bFindsMissingAgents = true;

	/** Health of a missing crew member when found. */
	UPROPERTY(EditAnywhere, Category = "Effect", meta = (ClampMin = "0.05", ClampMax = "1", EditCondition = "bFindsMissingAgents"))
	float FoundHealth01 = 0.3f;

	virtual void Apply(FDispatchEffectContext& Context) const override;
};

/** Publishes a gameplay event (quests, orchestrator, ambiance react to it). */
UCLASS(meta = (DisplayName = "Publish Gameplay Event"))
class DISPATCH_API UDispatchEffect_PublishEvent : public UDispatchMissionEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Effect")
	FGameplayTag EventTag;

	virtual void Apply(FDispatchEffectContext& Context) const override;
};

/** Hook for Blueprint effects: subclass in Blueprint and implement OnApply. */
UCLASS(Abstract, Blueprintable, meta = (DisplayName = "Blueprint Effect"))
class DISPATCH_API UDispatchEffect_Blueprint : public UDispatchMissionEffect
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintImplementableEvent, Category = "Dispatch")
	void OnApply(UDispatchSubsystem* Dispatch, const FGuid& MissionId, const TArray<FName>& TargetAgents) const;

	virtual void Apply(FDispatchEffectContext& Context) const override;
};
