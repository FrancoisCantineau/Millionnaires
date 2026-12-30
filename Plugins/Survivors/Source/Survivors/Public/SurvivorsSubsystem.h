#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SurvivorTypes.h"
#include "SurvivorsSubsystem.generated.h"

class USoundBase;
class USurvivorComponent;

/** What the save keeps of one survivor. */
USTRUCT(BlueprintType)
struct SURVIVORS_API FSurvivorSaveEntry
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Survivor")
	ESurvivorState State = ESurvivorState::Barricaded;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Survivor")
	float Trust = 0.f;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Survivor")
	bool bMet = false;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Survivor")
	bool bDoorOpened = false;

	/** Deals proposed to the player. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Survivor")
	TArray<FName> Offered;

	/** Deals done. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Survivor")
	TArray<FName> Completed;

	/** Deals whose awaited event happened. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Survivor")
	TArray<FName> EventsSeen;
};

USTRUCT()
struct SURVIVORS_API FSurvivorsSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	TMap<FName, FSurvivorSaveEntry> Survivors;

	/** What the player learned, for the deals that wait for it. */
	UPROPERTY(SaveGame)
	FGameplayTagContainer Known;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnSurvivorRegistered, USurvivorComponent*);
DECLARE_MULTICAST_DELEGATE_FourParams(FOnAnySurvivorLine, const FText& /*Speaker*/, const FText& /*Text*/, USoundBase* /*Voice*/, const AActor* /*Where*/);

/** Every survivor's state (saved, global record "Survivors") and the survivors loaded now. */
UCLASS()
class SURVIVORS_API USurvivorsSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static USurvivorsSubsystem* Get(const UObject* WorldContextObject);

	/** Loaded survivor with this id, or null. */
	UFUNCTION(BlueprintPure, Category = "Survivors")
	USurvivorComponent* FindSurvivor(FName SurvivorId) const;

	UFUNCTION(BlueprintPure, Category = "Survivors")
	TArray<USurvivorComponent*> GetLoadedSurvivors() const;

	/** Saved state of a survivor (false if never seen). */
	UFUNCTION(BlueprintPure, Category = "Survivors")
	bool GetSavedEntry(FName SurvivorId, FSurvivorSaveEntry& OutEntry) const;

	const FSurvivorSaveEntry* FindEntry(FName SurvivorId) const { return Data.Survivors.Find(SurvivorId); }
	void WriteEntry(FName SurvivorId, const FSurvivorSaveEntry& Entry);

	/** The player learned this (Event.Knowledge.Learned, any sender). */
	UFUNCTION(BlueprintPure, Category = "Survivors")
	bool IsKnown(FGameplayTag Knowledge) const { return Knowledge.IsValid() && Data.Known.HasTagExact(Knowledge); }

	/** Forgets every survivor's state (new game). Loaded survivors go back to their start. */
	UFUNCTION(BlueprintCallable, Category = "Survivors")
	void ResetAll();

	void RegisterSurvivor(USurvivorComponent* Survivor);
	void UnregisterSurvivor(USurvivorComponent* Survivor);

	/** A survivor was loaded (bridges attach to it). */
	FOnSurvivorRegistered OnSurvivorRegistered;

	/** Every line said, whoever says it (a subtitle bridge). Bound = no debug text. */
	FOnAnySurvivorLine OnAnyLineSpoken;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	FSurvivorsSaveData Data;
	TMap<FName, TWeakObjectPtr<USurvivorComponent>> Loaded;

	FGameplayTag KnowledgeTag;
	FDelegateHandle KnowledgeHandle;
};
