#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "LootableBodyComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBodySearched, AActor*, Body, AActor*, Searcher);

/**
 * Makes a body searchable: a fallen crewmate, a dead passenger, a creature's victim. Add it to
 * the pawn Blueprint. Searching takes a moment (noise), then everything in the owner's
 * inventories goes to the searcher.
 *
 * Off until the owner is down: it turns on when a bus event in ActivateOnEvents names the owner
 * as Sender (default Event.Crew.MemberDown, PlayerRecovery), or with SetSearchable / bStartsSearchable
 * for corpses placed in the level. No dependency on who publishes.
 *
 * Event.Loot.Opened then Event.Loot.Taken (Sender = body, AdditionalTags = Container.Body) are
 * published. Once searched, the prompt gives way to what else can be done with the body (carry it):
 * for good when nothing is left, for GiveWaySeconds when the searcher could not take everything.
 * Weapons held outside the inventory can be handed over by a weapon-side listener.
 */
UCLASS(ClassGroup = (Loot), meta = (BlueprintSpawnableComponent))
class LOOTSYSTEM_API ULootableBodyComponent : public UActorComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	ULootableBodyComponent();

	/** Shown in the prompt (Loot.Prompt.Search, "Search {0}"). Empty = game text Loot.DefaultBodyName ("the body"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FText BodyName;

	/** Searchable from the start (corpses placed in the level). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	bool bStartsSearchable = false;

	/** Bus events (by name, looked up at runtime) that make the owner searchable when it is their Sender. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TArray<FName> ActivateOnEvents = { TEXT("Event.Crew.MemberDown"), TEXT("Event.Crew.BodyRestored") };

	/** Bus events that make it unsearchable again (revived, carried away). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TArray<FName> DeactivateOnEvents;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "0.0"))
	float SearchDuration = 2.f;

	/** The search stops if the searcher moves farther than this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "50.0"))
	float MaxSearchDistance = 300.f;

	/** Search prompt hidden this long after a search that left something behind (full pockets). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "0.0", Units = "s"))
	float GiveWaySeconds = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Noise", meta = (ClampMin = "0.0"))
	float NoiseLoudness = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Noise", meta = (ClampMin = "0.0"))
	float NoiseRange = 900.f;

	UFUNCTION(BlueprintCallable, Category = "Loot")
	void SetSearchable(bool bInSearchable);

	UFUNCTION(BlueprintPure, Category = "Loot")
	bool IsSearchable() const { return bSearchable; }

	UFUNCTION(BlueprintPure, Category = "Loot")
	bool HasLoot() const;

	UFUNCTION(BlueprintPure, Category = "Loot")
	bool IsBeingSearched() const { return Searcher.IsValid(); }

	UPROPERTY(BlueprintAssignable, Category = "Loot")
	FOnBodySearched OnSearched;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool bSearchable = false;
	/** World time the search prompt comes back at; < 0 = never searched. */
	double GiveWayUntil = -1.0;
	TWeakObjectPtr<AActor> Searcher;
	FTimerHandle SearchTimer;
	FTimerHandle WatchTimer;
	TArray<TPair<FGameplayTag, FDelegateHandle>> BusHandles;

	FVector GetBodyLocation() const;
	void FinishSearch();
	void WatchSearcher();
	void CancelSearch();
	int32 TransferAllTo(AActor* Receiver);
	void Publish(const FGameplayTag& EventTag, AActor* Who, UObject* Payload) const;
};
