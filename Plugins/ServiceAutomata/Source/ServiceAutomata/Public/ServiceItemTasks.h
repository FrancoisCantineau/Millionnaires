#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ServiceTask.h"
#include "ServiceTypes.h"
#include "ServiceItemTasks.generated.h"

class UAudioComponent;
class UConsumableConfig;
class UItemDefinition;
class UServiceMessComponent;
class USoundBase;

/** Gives an item to the requester (a drink to take away, a coffee, a bandage). */
UCLASS(meta = (DisplayName = "Give Item"))
class SERVICEAUTOMATA_API UServiceTask_GiveItem : public UServiceTask
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TObjectPtr<UItemDefinition> Item;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "1"))
	int32 Quantity = 1;

	/** Said (and the step fails) when the requester has no room. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TArray<FServiceLine> NoRoomLines;

	virtual EServiceTaskStatus StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester) override;
	virtual FString Describe() const override;
};

/** The requester consumes something on the spot (a drink at the bar, a shot at the infirmary). */
UCLASS(meta = (DisplayName = "Apply Consumable"))
class SERVICEAUTOMATA_API UServiceTask_ApplyConsumable : public UServiceTask
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TObjectPtr<UConsumableConfig> Consumable;

	/** Said (and the step fails) when no effect applies (already full...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TArray<FServiceLine> NoEffectLines;

	virtual EServiceTaskStatus StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester) override;
};

/** Who holds the items of a Transfer Items step. */
UENUM(BlueprintType)
enum class EServiceItemHolder : uint8
{
	Requester,
	/** The automaton's own inventories (add an inventory component to it). */
	Automaton,
	/** The owner of the nearest spot of SpotTag (a locker with an inventory). */
	Spot
};

/** Moves items between the requester, the automaton and a stash (a porter, a cloakroom). */
UCLASS(meta = (DisplayName = "Transfer Items"))
class SERVICEAUTOMATA_API UServiceTask_TransferItems : public UServiceTask
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	EServiceItemHolder Source = EServiceItemHolder::Requester;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	EServiceItemHolder Destination = EServiceItemHolder::Automaton;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (Categories = "Service.Spot"))
	FGameplayTag SpotTag;

	/** Only items with one of these categories (never empty: weapons and keys stay with the player
	 *  unless you list them). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	FGameplayTagContainer ItemCategories;

	/** Units moved at most (0 = all that match). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "0"))
	int32 MaxUnits = 0;

	/** Said (and the step fails) when nothing could be moved. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TArray<FServiceLine> NothingLines;

	virtual EServiceTaskStatus StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester) override;

private:
	AActor* ResolveHolder(EServiceItemHolder Holder, UServiceAutomatonComponent* Automaton, AActor* Requester) const;
};

/** Finds the nearest dirty mess, walks to it, scrubs it, cleans it; repeats up to MaxMesses. */
UCLASS(meta = (DisplayName = "Clean Mess"))
class SERVICEAUTOMATA_API UServiceTask_CleanMess : public UServiceTask
{
	GENERATED_BODY()

public:
	/** Only messes closer than this (0 = anywhere on the level). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "0.0"))
	float SearchRadius = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "1"))
	int32 MaxMesses = 1;

	/** Scrubbing time; < 0 = each mess's own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	float ScrubSeconds = -1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TObjectPtr<USoundBase> ScrubSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "10.0"))
	float AcceptRadius = 70.f;

	virtual EServiceTaskStatus StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester) override;
	virtual EServiceTaskStatus TickTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester, float DeltaSeconds) override;
	virtual void AbortTask_Implementation(UServiceAutomatonComponent* Automaton) override;

private:
	TWeakObjectPtr<UServiceMessComponent> Mess;
	bool bScrubbing = false;
	float TimeLeft = 0.f;
	float Elapsed = 0.f;
	int32 Cleaned = 0;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Audio;

	bool GoToNextMess(UServiceAutomatonComponent* Automaton);
	void ReleaseMess(UServiceAutomatonComponent* Automaton);
};
