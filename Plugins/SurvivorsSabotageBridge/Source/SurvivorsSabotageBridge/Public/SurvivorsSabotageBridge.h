#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Core/ISaveable.h"
#include "StructUtils/InstancedStruct.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SurvivorTypes.h"
#include "SurvivorsSabotageBridge.generated.h"

class USurvivorComponent;
struct FEventContext;

/**
 * Deal reward: the survivor tells what it knows about the saboteur. It goes on the evidence board
 * as an unverified testimony. bLie (put it in the deal's Broken Rewards) makes it frame someone;
 * the culprit lies every time anyway.
 */
UCLASS(meta = (DisplayName = "Sabotage testimony"))
class SURVIVORSSABOTAGEBRIDGE_API USurvivorReward_SabotageTestimony : public USurvivorReward
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	bool bLie = false;

	virtual void Grant_Implementation(USurvivorComponent* Survivor, AActor* Player) override;
};

USTRUCT()
struct SURVIVORSSABOTAGEBRIDGE_API FSurvivorsSabotageSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FString> NotedAbsences;
};

/**
 * PROJECT GLUE between Survivors and Sabotage. A survivor and a suspect with the same id are the
 * same person.
 *  - The culprit leaves its hideout while preparing an act (USurvivorComponent::SetAway).
 *  - A survivor answering its intercom during an act has an alibi; nobody answering is noted.
 *  - Meeting a survivor puts it on the board.
 *  - Rightly accused: detained. Wrongly accused: hostile (no more deals).
 * The absences already noted are saved (record "SurvivorsSabotage").
 * Disable it and survivors know nothing of the sabotage.
 */
UCLASS()
class SURVIVORSSABOTAGEBRIDGE_API USurvivorsSabotageBridge : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	TArray<TPair<FGameplayTag, FDelegateHandle>> Handles;
	FDelegateHandle RegisteredHandle;
	TSet<FString> NotedAbsences;

	void UpdateAway();
	void HandleSurvivorRegistered(USurvivorComponent* Survivor);
	void HandleMet(const FEventContext& Context);
	void HandleAnswered(const FEventContext& Context);
	void HandleNoAnswer(const FEventContext& Context);
	void HandleSolved(const FEventContext& Context);
	void HandleWrongAccusation(const FEventContext& Context);
	void SetSurvivorState(FName SurvivorId, ESurvivorState NewState);
};
