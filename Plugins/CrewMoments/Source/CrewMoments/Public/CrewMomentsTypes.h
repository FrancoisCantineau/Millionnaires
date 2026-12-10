#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "CrewMomentsTypes.generated.h"

class USoundBase;

/** A crew member as the provider sees it. */
USTRUCT(BlueprintType)
struct CREWMOMENTS_API FCrewMomentMember
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Crew Moments")
	FName Id;

	UPROPERTY(BlueprintReadOnly, Category = "Crew Moments")
	FText Name;

	/** 0 = calm, 1 = breaking. */
	UPROPERTY(BlueprintReadOnly, Category = "Crew Moments")
	float Stress01 = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Crew Moments")
	float Fatigue01 = 0.f;

	/** Asleep members take part in nothing. */
	UPROPERTY(BlueprintReadOnly, Category = "Crew Moments")
	bool bAwake = true;
};

/** One line of a scene. */
USTRUCT(BlueprintType)
struct CREWMOMENTS_API FCrewSceneLine
{
	GENERATED_BODY()

	/** A member id; None = any participant (not the previous speaker if possible). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	FName Speaker;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene", meta = (MultiLine = true))
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	TObjectPtr<USoundBase> Voice = nullptr;
};

/**
 * A short talk during a moment. Picked among the scenes matching the moment's contexts whose
 * required members are all taking part and whose knowledge conditions hold: unseen ones first,
 * then the highest Priority, then at random.
 */
USTRUCT(BlueprintType)
struct CREWMOMENTS_API FCrewScene
{
	GENERATED_BODY()

	/** Unique across all sets (seen-once memory). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	FName SceneId;

	/** Moments it can play in (Moment.Meal, Moment.Keepsake.NadiaPhoto...). Any one matches. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene", meta = (Categories = "Moment"))
	FGameplayTagContainer Contexts;

	/** Members who must take part (their story). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	TArray<FName> RequiredMembers;

	/** Plays only once all of these are known (follow-ups). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	FGameplayTagContainer RequiredKnowledge;

	/** Never plays once any of these is known. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	FGameplayTagContainer BlockedByKnowledge;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	bool bOnce = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	int32 Priority = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene", meta = (TitleProperty = "Text"))
	TArray<FCrewSceneLine> Lines;

	/** Learned once the scene played (codes, clues: Event.Knowledge.Learned). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	FGameplayTagContainer Teaches;

	/** Extra stress relief for every participant (a good laugh, a hard truth: negative). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float ExtraRelief01 = 0.f;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UCrewMomentsCrew : public UInterface
{
	GENERATED_BODY()
};

/**
 * The crew, as a crew system knows it. Implemented by a bridge (e.g. DispatchCrewMoments) and
 * registered with UCrewMomentsSubsystem::SetCrewProvider. Without one, moments are unavailable.
 */
class CREWMOMENTS_API ICrewMomentsCrew
{
	GENERATED_BODY()

public:
	/** Members aboard (in the hub), awake or not. */
	virtual TArray<FCrewMomentMember> GetCrewAboard() const = 0;
	/** Positive = more stress. */
	virtual void ChangeStress(FName MemberId, float Delta01) = 0;
	virtual float GetStock(FGameplayTag Resource) const = 0;
	/** Takes Amount; false (and takes nothing) if there is not enough. */
	virtual bool TakeStock(FGameplayTag Resource, float Amount) = 0;
	virtual bool SendToRest(FName MemberId, float Hours) = 0;
};
