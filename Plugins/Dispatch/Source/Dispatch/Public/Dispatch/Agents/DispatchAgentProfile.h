#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "Dispatch/Core/DispatchCrewTypes.h"
#include "DispatchAgentProfile.generated.h"

class UTexture2D;
class APawn;

/**
 * What the Dispatch needs to know about an agent it can send on missions:
 * identity for the UI and the numbers used by the success chance.
 * One asset per character, referenced by a UDispatchAgentComponent on the character.
 */
UCLASS(BlueprintType)
class DISPATCH_API UDispatchAgentProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Stable identifier used when selecting this agent for missions. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	FName AgentId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	TObjectPtr<UTexture2D> Portrait = nullptr;

	/** Skill ratings (0..10) used for mission success computation. Missing skill = 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	TMap<EDispatchMissionSkill, int32> SkillRatings10;

	/** Affinity multiplier per mission location. 1.0 neutral, >1 better, <1 worse. Missing = 1.0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	TMap<EDispatchMissionLocation, float> LocationAffinityMultipliers;

	/** Flat bonus added to the mission success chance (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FlatSuccessBonus01 = 0.0f;

	/** Legacy flat equipment bonus (0..1). Real gear now goes in StartingLoadout / the agent's loadout. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EquipmentBonus01 = 0.0f;

	/** Job shown in the UI ("Mechanic", "Cook", "Security officer"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	FText Role;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent", meta = (MultiLine = true))
	FText Biography;

	/** Personality and background (Dispatch.Trait.Brave, Dispatch.Trait.Claustrophobic...). Events can test them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	FGameplayTagContainer Traits;

	/** Units of a resource this agent can bring back on his own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent", meta = (ClampMin = "0.0"))
	float CarryCapacity = 4.f;

	/** Cuts the damage taken (0.2 = -20 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent", meta = (ClampMin = "0.0", ClampMax = "0.9"))
	float Toughness01 = 0.f;

	/** Cuts the stress gained (0.3 = -30 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent", meta = (ClampMin = "0.0", ClampMax = "0.9"))
	float Composure01 = 0.f;

	/** How many pieces of gear the agent can take out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent", meta = (ClampMin = "0", ClampMax = "8"))
	int32 MaxLoadoutSlots = 2;

	/** Gear owned when joining the crew. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	TArray<FDispatchLoadoutEntry> StartingLoadout;

	/** Character the player takes over when this crew member relays a fallen one (FPS mode). Empty = default player pawn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	TSoftClassPtr<APawn> PlayablePawnClass;

	/** Part of the crew from the start. Off = must be found and hired (lost crewmate). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	bool bInCrewAtStart = true;

	/** Display name, or the asset id when empty. */
	FText GetDisplayNameOrId() const
	{
		return DisplayName.IsEmpty() ? FText::FromName(AgentId.IsNone() ? GetFName() : AgentId) : DisplayName;
	}

	/** AgentId, or the asset name when empty (never None). */
	FName GetAgentIdOrName() const { return AgentId.IsNone() ? GetFName() : AgentId; }

	UFUNCTION(BlueprintPure, Category = "Dispatch|Agent")
	int32 GetSkillRating10(EDispatchMissionSkill Skill) const
	{
		const int32* Found = SkillRatings10.Find(Skill);
		return Found ? FMath::Clamp(*Found, 0, 10) : 0;
	}

	UFUNCTION(BlueprintPure, Category = "Dispatch|Agent")
	float GetLocationAffinityMultiplier(EDispatchMissionLocation Location) const
	{
		const float* Found = LocationAffinityMultipliers.Find(Location);
		return Found ? *Found : 1.0f;
	}
};
