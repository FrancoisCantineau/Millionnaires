#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "CrewMomentsTypes.h"
#include "UObject/Object.h"
#include "CrewMomentActivity.generated.h"

class ACrewMomentSpot;
class AActor;
class UItemDefinition;
class USoundBase;
class UCrewMomentsSubsystem;

/** What a moment did: who took part, how much it helped, what the scene is about. */
USTRUCT(BlueprintType)
struct CREWMOMENTS_API FCrewMomentOutcome
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Crew Moments")
	TArray<FName> Participants;

	/** Stress removed per member (0.1 = -10 %). */
	UPROPERTY(BlueprintReadWrite, Category = "Crew Moments")
	TMap<FName, float> Relief;

	UPROPERTY(BlueprintReadWrite, Category = "Crew Moments")
	FGameplayTagContainer SceneContexts;

	/** The member the moment is about (keepsake owner, sleeper): their scenes win. */
	UPROPERTY(BlueprintReadWrite, Category = "Crew Moments")
	FName FocusMember;

	/** Played at the spot (a record). */
	UPROPERTY(BlueprintReadWrite, Category = "Crew Moments")
	TObjectPtr<USoundBase> Music = nullptr;

	/** False: no relief, no scene (e.g. music played again too soon). */
	UPROPERTY(BlueprintReadWrite, Category = "Crew Moments")
	bool bCounts = true;
};

/**
 * What a moment spot lets the player do with the crew. Instanced on the spot. Subclass for new
 * moments (C++; Blueprint through BlueprintNativeEvents is not needed for the four built-ins).
 */
UCLASS(Abstract, EditInlineNew, DefaultToInstanced, CollapseCategories)
class CREWMOMENTS_API UCrewMomentActivity : public UObject
{
	GENERATED_BODY()

public:
	/** What the moment is: scene context and cooldown key. Empty = the class default (Moment.Meal...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moment", meta = (Categories = "Moment"))
	FGameplayTag Context;

	/** Game hours before the same kind of moment brings relief again (0 = none). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moment", meta = (ClampMin = "0.0"))
	float CooldownHours = 0.f;

	/** Stress removed from each participant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moment", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ReliefPerMember01 = 0.1f;

	FGameplayTag GetContextTag() const { return Context.IsValid() ? Context : GetDefaultContext(); }

	/** Prompt; includes why it cannot be done now. */
	virtual FText GetPrompt(AActor* Player, const ACrewMomentSpot* Spot) const { return FText::GetEmpty(); }

	/** Empty = can be done. */
	virtual FText GetUnavailableReason(AActor* Player, const ACrewMomentSpot* Spot) const { return FText::GetEmpty(); }

	/** Pays the cost and fills the outcome. False = nothing happened. */
	virtual bool Run(AActor* Player, ACrewMomentSpot* Spot, FCrewMomentOutcome& Out) { return false; }

protected:
	virtual FGameplayTag GetDefaultContext() const { return FGameplayTag(); }
	UCrewMomentsSubsystem* GetMoments(const UObject* WorldContext) const;
	bool IsOnCooldown(const UObject* WorldContext) const;
	static FText CooldownSuffix(const FText& Prompt);
};

/** A meal shared by everyone awake, at a table. Costs supplies per person; the more at the table, the better. */
UCLASS(meta = (DisplayName = "Shared meal"))
class CREWMOMENTS_API UCrewMomentActivity_Meal : public UCrewMomentActivity
{
	GENERATED_BODY()

protected:
	virtual FGameplayTag GetDefaultContext() const override;

public:
	UCrewMomentActivity_Meal();

	/** Empty = Resource.Food (by name). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meal", meta = (Categories = "Resource"))
	FGameplayTag Resource;

	/** The player eats too. Half a ration: at a whole one, a daily meal together doubled what the crew eats. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meal", meta = (ClampMin = "0.0"))
	float AmountPerPerson = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meal", meta = (ClampMin = "1"))
	int32 MinMembers = 2;

	/** Extra relief per member beyond MinMembers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meal", meta = (ClampMin = "0.0", ClampMax = "0.2"))
	float TogethernessBonus01 = 0.02f;

	virtual FText GetPrompt(AActor* Player, const ACrewMomentSpot* Spot) const override;
	virtual FText GetUnavailableReason(AActor* Player, const ACrewMomentSpot* Spot) const override;
	virtual bool Run(AActor* Player, ACrewMomentSpot* Spot, FCrewMomentOutcome& Out) override;

private:
	FGameplayTag GetResource() const;
	float GetCost(int32 Members) const { return AmountPerPerson * static_cast<float>(Members + 1); }
};

/**
 * A record player (a piano roll, a tape deck). A record the player carries is added to the
 * collection when first put on; then the spot plays the collection in turn. Fans of a record
 * feel it more. Too soon after the last time: the music plays, nothing more.
 */
UCLASS(meta = (DisplayName = "Music"))
class CREWMOMENTS_API UCrewMomentActivity_Music : public UCrewMomentActivity
{
	GENERATED_BODY()

protected:
	virtual FGameplayTag GetDefaultContext() const override;

public:
	UCrewMomentActivity_Music();

	virtual FText GetPrompt(AActor* Player, const ACrewMomentSpot* Spot) const override;
	virtual FText GetUnavailableReason(AActor* Player, const ACrewMomentSpot* Spot) const override;
	virtual bool Run(AActor* Player, ACrewMomentSpot* Spot, FCrewMomentOutcome& Out) override;

private:
	/** A carried record not in the collection yet, else the next one of the collection. */
	UItemDefinition* PickRecord(AActor* Player, bool& bOutNew) const;
	int32 NextIndex = 0;
};

/** A keepsake board / the crew lockers: give back a carried keepsake to its owner, if aboard and awake. */
UCLASS(meta = (DisplayName = "Give back a keepsake"))
class CREWMOMENTS_API UCrewMomentActivity_Keepsake : public UCrewMomentActivity
{
	GENERATED_BODY()

protected:
	virtual FGameplayTag GetDefaultContext() const override;

public:
	UCrewMomentActivity_Keepsake();

	virtual FText GetPrompt(AActor* Player, const ACrewMomentSpot* Spot) const override;
	virtual FText GetUnavailableReason(AActor* Player, const ACrewMomentSpot* Spot) const override;
	virtual bool Run(AActor* Player, ACrewMomentSpot* Spot, FCrewMomentOutcome& Out) override;

private:
	/** First carried keepsake whose owner is aboard and awake (else the first carried one). */
	UItemDefinition* FindKeepsake(AActor* Player, bool& bOutOwnerHere) const;
};

/** A bunk: let someone sleep (they cannot be sent out meanwhile). Owner set = that member's bunk; else the most worn out. */
UCLASS(meta = (DisplayName = "Let someone sleep"))
class CREWMOMENTS_API UCrewMomentActivity_Rest : public UCrewMomentActivity
{
	GENERATED_BODY()

protected:
	virtual FGameplayTag GetDefaultContext() const override;

public:
	UCrewMomentActivity_Rest();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rest")
	FName OwnerId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rest", meta = (ClampMin = "0.5"))
	float Hours = 8.f;

	virtual FText GetPrompt(AActor* Player, const ACrewMomentSpot* Spot) const override;
	virtual FText GetUnavailableReason(AActor* Player, const ACrewMomentSpot* Spot) const override;
	virtual bool Run(AActor* Player, ACrewMomentSpot* Spot, FCrewMomentOutcome& Out) override;

private:
	bool PickSleeper(const UObject* WorldContext, FCrewMomentMember& OutMember) const;
};
