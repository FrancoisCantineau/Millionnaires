#pragma once

#include "CoreMinimal.h"
#include "BagScreenTypes.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "InputCoreTypes.h"
#include "Interfaces/InputReceiverInterface.h"
#include "Subsystems/WorldSubsystem.h"
#include "BagScreenSubsystem.generated.h"

class APawn;
class APlayerController;
class UBagScreenWidget;

/** Adds lines that are not in an inventory. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnGatherBag, AActor& /*User*/, TArray<FBagEntry>& /*Entries*/);
/** Adds what can be done with a line (FBagEntry::Actions), or completes its texts. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnDescribeBagEntry, AActor& /*User*/, FBagEntry& /*Entry*/);

/**
 * The bag of the local player: opens and closes its screen, lists what the pawn carries, runs the actions.
 * It knows inventories and nothing else: what an item is good for comes from the bridges that listen to
 * OnGather and OnDescribe. The game is not paused.
 *
 * On the bus: Event.Bag.Opened, Event.Bag.Closed (Sender = the pawn). Texts: Bag.*. Console: bag.*.
 */
UCLASS()
class BAGSCREEN_API UBagScreenSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBagScreenSubsystem* Get(const UObject* WorldContext);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	FOnGatherBag OnGather;
	FOnDescribeBagEntry OnDescribe;

	/** False if there is no player to open it for, or another screen has the mouse. */
	UFUNCTION(BlueprintCallable, Category = "Bag")
	bool Open();

	UFUNCTION(BlueprintCallable, Category = "Bag")
	void Close();

	UFUNCTION(BlueprintPure, Category = "Bag")
	bool IsOpen() const { return Widget != nullptr; }

	/** Everything User carries, with what can be done with it. What bridges add comes first. */
	TArray<FBagEntry> GatherEntries(AActor& User) const;

	/** Slots taken and slots in all, every inventory of User together. */
	static void CountSlots(const AActor& User, int32& OutUsed, int32& OutTotal);

	/** Runs an action of a line made by GatherEntries. Nothing happens if what it is about has gone meanwhile. */
	static FText Perform(const FBagEntry& Entry, FName ActionId);

	// ---- For the screen ----

	/** The pawn whose bag is open. Null once the player has another body. */
	APawn* GetUser() const;

	/** One of the keys that open the bag. */
	bool IsOpenKey(const FKey& Key) const { return OpenKeys.Contains(Key); }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	APlayerController* GetPlayer() const;
	void EnsurePlayerComponent();
	void ReadOpenKeys(const APlayerController& Player);

	UPROPERTY(Transient)
	TObjectPtr<UBagScreenWidget> Widget;

	TWeakObjectPtr<APawn> BagUser;
	TArray<FKey> OpenKeys;
	TArray<TPair<FGameplayTag, FDelegateHandle>> CloseHandles;
	FTimerHandle EnsureTimer;
};

/** Hears the key of the bag (Action.Inventory.Open). Added to the player by UBagScreenSubsystem. */
UCLASS(ClassGroup = (Inventory), meta = (BlueprintSpawnableComponent))
class BAGSCREEN_API UBagInputComponent : public UActorComponent, public IInputReceiverInterface
{
	GENERATED_BODY()

public:
	UBagInputComponent();

	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

private:
	FInputPressFilter Press;
};
