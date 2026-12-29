#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "CrewTalentBook.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CrewTalentsSubsystem.generated.h"

class AActor;

USTRUCT()
struct CREWTALENTS_API FCrewInjury
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FName Talent;

	UPROPERTY(SaveGame)
	float DaysLeft = 0.f;
};

/** What the game did to one member. */
USTRUCT()
struct CREWTALENTS_API FCrewMemberRecord
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FName MemberId;

	UPROPERTY(SaveGame)
	float Experience = 0.f;

	UPROPERTY(SaveGame)
	TArray<FCrewInjury> Injuries;
};

USTRUCT()
struct CREWTALENTS_API FCrewTalentsSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	TArray<FCrewMemberRecord> Members;

	/** What was added to the bonds of the book, so that the book can still be balanced. */
	UPROPERTY(SaveGame)
	TArray<FCrewBond> LearntBonds;
};

/** One named reason why a team does better or worse. */
USTRUCT(BlueprintType)
struct CREWTALENTS_API FCrewReason
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Crew Talents")
	FText Name;

	UPROPERTY(BlueprintReadOnly, Category = "Crew Talents")
	float Chance01 = 0.f;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnCrewLevelUp, FName /*MemberId*/, int32 /*Level*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnCrewInjured, FName /*MemberId*/, const FCrewTalent& /*Injury*/);

/**
 * Who is good at what, where, and with whom. Members are ids; places and jobs are tags given by the
 * caller, so any game can ask. Lives with the game instance and is saved ("CrewTalents").
 *
 * In first person: a bridge says who the player is (SetControlled) and what the place is like
 * (SetSurroundings); others multiply what they do by GetPawnStat, which is 1 for anybody else.
 *
 * Console: crew.talents <member>, crew.xp <member> <amount>, crew.hurt <member>.
 */
UCLASS()
class CREWTALENTS_API UCrewTalentsSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	static UCrewTalentsSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Replaces the book of the settings (another game mode, a test). */
	UFUNCTION(BlueprintCallable, Category = "Crew Talents")
	void SetBook(UCrewTalentBook* InBook);

	// ---- Who they are ----

	/** Job, talents, flaws, fears, then the injuries of the moment. */
	TArray<const FCrewTalent*> GetTalents(FName MemberId) const;

	/** Name of their job (empty if the book does not know them). */
	UFUNCTION(BlueprintPure, Category = "Crew Talents")
	FText GetJobName(FName MemberId) const;

	/** What they multiply Stat by, in this context (1 = like everybody). Teammates' effects are not in it. */
	UFUNCTION(BlueprintPure, Category = "Crew Talents", meta = (Categories = "Crew.Stat"))
	float GetStat(FName MemberId, FGameplayTag Stat, const FGameplayTagContainer& Context) const;

	/** The same with what the others of Team do for them. Adds Crew.Context.Alone or Team to Context. */
	float GetStatInTeam(FName MemberId, FGameplayTag Stat, const FGameplayTagContainer& Context, const TArray<FName>& Team) const;

	/** Why this team does better or worse than another: talents that count here, then bonds. */
	TArray<FCrewReason> GetTeamReasons(const TArray<FName>& Team, const FGameplayTagContainer& Context) const;

	/** Context of a job done by Team. */
	static FGameplayTagContainer WithTeam(const FGameplayTagContainer& Context, const TArray<FName>& Team);

	// ---- Experience ----

	UFUNCTION(BlueprintCallable, Category = "Crew Talents")
	void AddExperience(FName MemberId, float Amount);

	/** 1 = beginner. */
	UFUNCTION(BlueprintPure, Category = "Crew Talents")
	int32 GetLevel(FName MemberId) const;

	// ---- Bonds ----

	/** -1..1. */
	UFUNCTION(BlueprintPure, Category = "Crew Talents")
	float GetBond(FName MemberA, FName MemberB) const;

	UFUNCTION(BlueprintCallable, Category = "Crew Talents")
	void AddBond(FName MemberA, FName MemberB, float Delta);

	// ---- Injuries ----

	/** An injury of the book they do not have yet, always the same for the same Seed. False if there is none left. */
	UFUNCTION(BlueprintCallable, Category = "Crew Talents")
	bool Injure(FName MemberId, int32 Seed);

	/** Days of rest: injuries heal. */
	UFUNCTION(BlueprintCallable, Category = "Crew Talents")
	void PassDays(float Days);

	// ---- The one the player is ----

	UFUNCTION(BlueprintCallable, Category = "Crew Talents")
	void SetControlled(FName MemberId, AActor* Pawn);

	UFUNCTION(BlueprintPure, Category = "Crew Talents")
	FName GetControlled() const { return Controlled; }

	/** Tags of the place the player is in (Zone.Trait.Dark...). */
	UFUNCTION(BlueprintCallable, Category = "Crew Talents")
	void SetSurroundings(const FGameplayTagContainer& Tags);

	const FGameplayTagContainer& GetSurroundings() const { return Surroundings; }

	/** How tired and afraid the controlled member is (0..1): both spoil the hands. */
	UFUNCTION(BlueprintCallable, Category = "Crew Talents")
	void SetCondition(float Fatigue01, float Stress01);

	/** Multiplier for something Actor does. 1 unless Actor is the pawn of the player. */
	UFUNCTION(BlueprintPure, Category = "Crew Talents", meta = (Categories = "Crew.Stat"))
	float GetPawnStat(const AActor* Actor, FGameplayTag Stat) const;

	/** Shortcut for bridges: 1 without the subsystem. */
	static float PawnStat(const AActor* Actor, FGameplayTag Stat);

	FOnCrewLevelUp OnLevelUp;
	FOnCrewInjured OnInjured;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	const FCrewMemberRecord* FindRecord(FName MemberId) const;
	FCrewMemberRecord& FindOrAddRecord(FName MemberId);
	/** How much a talent counts at the level of its owner (1 at level 1). */
	float GetStrength(const FCrewTalent& Talent, int32 Level) const;
	void Publish(const FGameplayTag& Tag, FName MemberId, float Magnitude) const;

	UPROPERTY(Transient)
	TObjectPtr<UCrewTalentBook> Book;

	FCrewTalentsSaveData State;

	FName Controlled;
	TWeakObjectPtr<AActor> ControlledPawn;
	FGameplayTagContainer Surroundings;
	float ControlledFatigue01 = 0.f;
	float ControlledStress01 = 0.f;
};
