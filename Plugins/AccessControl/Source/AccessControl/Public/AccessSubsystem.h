#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "AccessSubsystem.generated.h"

struct FEventContext;

USTRUCT()
struct ACCESSCONTROL_API FAccessSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FName> UnlockedLocks;

	UPROPERTY()
	FGameplayTagContainer Knowledge;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKnowledgeLearned, FGameplayTag, Knowledge);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAccessRestored);

/**
 * What the player knows (door codes, passwords: Knowledge.Code.Infirmary...) and which locks
 * are open for good. Saved through SaveFramework (global record "Access").
 * Learns from Event.Knowledge.Learned on the event bus (tags in AdditionalTags).
 */
UCLASS()
class ACCESSCONTROL_API UAccessSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Access")
	void Learn(FGameplayTag Knowledge);

	UFUNCTION(BlueprintPure, Category = "Access")
	bool Knows(FGameplayTag Knowledge) const { return Knowledge.IsValid() && KnownTags.HasTagExact(Knowledge); }

	UFUNCTION(BlueprintPure, Category = "Access")
	FGameplayTagContainer GetKnowledge() const { return KnownTags; }

	void MarkUnlocked(FName LockId);
	void MarkLocked(FName LockId);
	bool IsMarkedUnlocked(FName LockId) const { return UnlockedLocks.Contains(LockId); }

	/** New game. */
	UFUNCTION(BlueprintCallable, Category = "Access")
	void ResetAccess();

	UPROPERTY(BlueprintAssignable, Category = "Access")
	FOnKnowledgeLearned OnKnowledgeLearned;

	/** After a load: placed locks reload their state. */
	UPROPERTY(BlueprintAssignable, Category = "Access")
	FOnAccessRestored OnAccessRestored;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	FGameplayTagContainer KnownTags;
	TSet<FName> UnlockedLocks;
	FDelegateHandle LearnHandle;

	void HandleLearned(const FEventContext& Context);
};
