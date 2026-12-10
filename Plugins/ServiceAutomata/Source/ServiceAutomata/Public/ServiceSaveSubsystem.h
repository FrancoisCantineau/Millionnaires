#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "ServiceSaveSubsystem.generated.h"

/** Saved state of one automaton. */
USTRUCT(BlueprintType)
struct SERVICEAUTOMATA_API FServiceAutomatonSave
{
	GENERATED_BODY()

	/** Uses left of the limited requests. */
	UPROPERTY(BlueprintReadWrite, Category = "Service")
	TMap<FName, int32> UsesLeft;

	UPROPERTY(BlueprintReadWrite, Category = "Service")
	bool bMalfunctioning = false;
};

USTRUCT()
struct SERVICEAUTOMATA_API FServiceSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FName, FServiceAutomatonSave> Automata;

	UPROPERTY()
	TSet<FName> CleanedMesses;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnServiceSaveRestored);

/** Remembers the automata (uses left, malfunctions) and the cleaned messes. Saved (global record "ServiceAutomata"). */
UCLASS()
class SERVICEAUTOMATA_API UServiceSaveSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	static UServiceSaveSubsystem* Get(const UObject* WorldContextObject);

	bool FindAutomaton(FName Id, FServiceAutomatonSave& OutState) const;
	void StoreAutomaton(FName Id, const FServiceAutomatonSave& InState);

	bool IsMessCleaned(FName MessId) const { return CleanedMesses.Contains(MessId); }
	void SetMessCleaned(FName MessId, bool bCleaned);

	/** New game: every automaton full again, every mess back. */
	UFUNCTION(BlueprintCallable, Category = "Service")
	void ResetAll();

	UPROPERTY(BlueprintAssignable, Category = "Service")
	FOnServiceSaveRestored OnRestored;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	TMap<FName, FServiceAutomatonSave> Automata;
	TSet<FName> CleanedMesses;
};
