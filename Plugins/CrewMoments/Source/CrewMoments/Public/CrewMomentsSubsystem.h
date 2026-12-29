#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "CrewMomentsTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CrewMomentsSubsystem.generated.h"

class UCrewConversationSet;
class UItemDefinition;
class AActor;
class USoundBase;

DECLARE_MULTICAST_DELEGATE_FourParams(FOnAnyCrewMomentLine, const FText& /*Speaker*/, const FText& /*Text*/, USoundBase* /*Voice*/, const AActor* /*Where*/);

USTRUCT()
struct CREWMOMENTS_API FCrewMomentsSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FName> SeenScenes;

	UPROPERTY()
	FGameplayTagContainer Knowledge;

	/** Moment context -> game time (seconds) it can bring relief again. */
	UPROPERTY()
	TMap<FGameplayTag, double> ReadyAt;

	/** Records put on at least once: they stay in the collection. */
	UPROPERTY()
	TArray<TSoftObjectPtr<UItemDefinition>> Records;
};

/**
 * Shared state of the crew moments: the crew provider, scenes seen, what is known, cooldowns
 * (on the game clock when GameplayCore's clock runs, else on real time), the record collection.
 * Saved (global record "CrewMoments").
 */
UCLASS()
class CREWMOMENTS_API UCrewMomentsSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	static UCrewMomentsSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// --- Crew ---

	/** Provider: an object implementing ICrewMomentsCrew (a bridge). Null = none. */
	UFUNCTION(BlueprintCallable, Category = "Crew Moments")
	void SetCrewProvider(UObject* Provider);

	ICrewMomentsCrew* GetCrew() const;

	/** Awake members aboard. */
	TArray<FCrewMomentMember> GetAwakeCrew() const;

	bool FindMember(FName MemberId, FCrewMomentMember& OutMember) const;

	// --- Knowledge ---

	UFUNCTION(BlueprintPure, Category = "Crew Moments")
	bool Knows(const FGameplayTagContainer& Tags) const { return Data.Knowledge.HasAll(Tags); }

	/** Adds and publishes Event.Knowledge.Learned (soft link) with the new tags. */
	UFUNCTION(BlueprintCallable, Category = "Crew Moments")
	void Learn(const FGameplayTagContainer& Tags);

	// --- Cooldowns (by moment context) ---

	UFUNCTION(BlueprintPure, Category = "Crew Moments")
	bool IsOnCooldown(FGameplayTag Context) const;

	void StartCooldown(FGameplayTag Context, float Hours);

	// --- Scenes ---

	/** Best scene for these contexts and participants (null if none). FocusMember's scenes win ties. */
	const FCrewScene* PickScene(const FGameplayTagContainer& Contexts, const TArray<FName>& Participants, FName FocusMember) const;

	void MarkSeen(const FCrewScene& Scene);

	// --- Records ---

	UFUNCTION(BlueprintPure, Category = "Crew Moments")
	TArray<UItemDefinition*> GetRecords() const;

	void AddRecord(UItemDefinition* Record);

	/** Every line said, whoever says it (a subtitle bridge). Bound = no debug text. */
	FOnAnyCrewMomentLine OnAnyLineSpoken;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

	/** Debug (moments.list). */
	void DumpToLog() const;

private:
	double GetNowSeconds() const;
	void LoadConversationSets();

	FCrewMomentsSaveData Data;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UCrewConversationSet>> Sets;

	UPROPERTY(Transient)
	TObjectPtr<UObject> CrewProvider;

	FDelegateHandle KnowledgeHandle;
	FGameplayTag KnowledgeTag;
};
