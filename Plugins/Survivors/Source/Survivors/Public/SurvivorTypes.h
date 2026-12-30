#pragma once

#include "CoreMinimal.h"
#include "Core/GameplayEventContext.h"
#include "GameplayTagContainer.h"
#include "UObject/Object.h"
#include "SurvivorTypes.generated.h"

class AActor;
class UItemDefinition;
class USoundBase;
class USurvivorComponent;

/** Where a survivor stands. */
UENUM(BlueprintType)
enum class ESurvivorState : uint8
{
	/** Locked in, talks through the door or the intercom. */
	Barricaded,
	/** Opened its hideout to the player. */
	Open,
	/** Refuses to deal (threatened, wrongly accused...). Door locked. */
	Hostile,
	/** Locked up by the player (caught, arrested). */
	Detained,
	/** Left (fled, evacuated). The actor is hidden. */
	Gone,
	/** Dead. */
	Dead
};

/** A spoken line: voice + subtitle. */
USTRUCT(BlueprintType)
struct SURVIVORS_API FSurvivorLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	TObjectPtr<USoundBase> Voice = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor", meta = (MultiLine = true))
	FText Subtitle;

	bool IsEmpty() const { return !Voice && Subtitle.IsEmpty(); }
};

// ---------------------------------------------------------------------------------------------
// What a deal asks
// ---------------------------------------------------------------------------------------------

/**
 * What the survivor wants before it pays. Subclass in C++ or Blueprint for new demands.
 * Event-driven conditions (something must happen in the world) override GetWatchedEvent /
 * MatchesEvent: the survivor remembers (saved) once it happened.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class SURVIVORS_API USurvivorDealCondition : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Survivor")
	bool IsMet(USurvivorComponent* Survivor, AActor* Player) const;
	virtual bool IsMet_Implementation(USurvivorComponent* Survivor, AActor* Player) const { return true; }

	/** Called once, when the deal is completed (take the item...). */
	UFUNCTION(BlueprintNativeEvent, Category = "Survivor")
	void Fulfil(USurvivorComponent* Survivor, AActor* Player);
	virtual void Fulfil_Implementation(USurvivorComponent* Survivor, AActor* Player) {}

	/** Said when the player comes back before the condition is met (else the offer is repeated). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	FSurvivorLine UnmetLine;

	/** Event-driven conditions: the bus event to watch (invalid = not event-driven). */
	virtual FGameplayTag GetWatchedEvent() const { return FGameplayTag(); }
	virtual bool MatchesEvent(const FEventContext& Context) const { return false; }
	/** Only counts if it happens after the deal was offered. */
	virtual bool MustHappenAfterOffer() const { return true; }
	/** Said (and relayed on the intercom) when the watched event happens. */
	virtual const FSurvivorLine* GetHappenedLine() const { return nullptr; }
};

/** The survivor wants an item (insulin, food, a weapon, a bottle of champagne). */
UCLASS(meta = (DisplayName = "Bring an item"))
class SURVIVORS_API USurvivorCondition_GiveItem : public USurvivorDealCondition
{
	GENERATED_BODY()

public:
	/** This exact item... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	TObjectPtr<UItemDefinition> Item = nullptr;

	/** ...or any item of this category (Item.Medical...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	FGameplayTag ItemCategory;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor", meta = (ClampMin = "1"))
	int32 Quantity = 1;

	virtual bool IsMet_Implementation(USurvivorComponent* Survivor, AActor* Player) const override;
	virtual void Fulfil_Implementation(USurvivorComponent* Survivor, AActor* Player) override;

private:
	UItemDefinition* FindMatchingItem(const AActor* Player) const;
};

/**
 * Something must happen in the world: power back in its zone (Event.Incident.Resolved +
 * Incident.Power + Zone.X), a creature killed, a quest step... Any bus event, filtered by tags.
 */
UCLASS(meta = (DisplayName = "Wait for an event"))
class SURVIVORS_API USurvivorCondition_Event : public USurvivorDealCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	FGameplayTag EventTag;

	/** The event's AdditionalTags must contain all of these (hierarchical: Zone.Quarter matches Zone.Quarter.Deck2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	FGameplayTagContainer RequiredTags;

	/** The event's Name must be this (None = any). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	FName RequiredName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	bool bMustHappenAfterOffer = true;

	/** Said when it happens, relayed on the ship's speakers ("The lights are back! Come see me."). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	FSurvivorLine HappenedLine;

	virtual bool IsMet_Implementation(USurvivorComponent* Survivor, AActor* Player) const override;
	virtual FGameplayTag GetWatchedEvent() const override { return EventTag; }
	virtual bool MatchesEvent(const FEventContext& Context) const override;
	virtual bool MustHappenAfterOffer() const override { return bMustHappenAfterOffer; }
	virtual const FSurvivorLine* GetHappenedLine() const override { return HappenedLine.IsEmpty() ? nullptr : &HappenedLine; }
};

/** The survivor must trust the player enough. */
UCLASS(meta = (DisplayName = "Trust at least"))
class SURVIVORS_API USurvivorCondition_Trust : public USurvivorDealCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor", meta = (ClampMin = "0", ClampMax = "100"))
	float MinTrust = 50.f;

	virtual bool IsMet_Implementation(USurvivorComponent* Survivor, AActor* Player) const override;
};

// ---------------------------------------------------------------------------------------------
// What a deal gives
// ---------------------------------------------------------------------------------------------

/** What the survivor gives (or pretends to give). Subclass in C++ or Blueprint. */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class SURVIVORS_API USurvivorReward : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Survivor")
	void Grant(USurvivorComponent* Survivor, AActor* Player);
	virtual void Grant_Implementation(USurvivorComponent* Survivor, AActor* Player) {}
};

/** Items: money (a currency item), a key, a weapon... or a fake (counterfeit chips, an empty case). */
UCLASS(meta = (DisplayName = "Give items"))
class SURVIVORS_API USurvivorReward_GiveItem : public USurvivorReward
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	TObjectPtr<UItemDefinition> Item = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor", meta = (ClampMin = "1"))
	int32 Quantity = 1;

	virtual void Grant_Implementation(USurvivorComponent* Survivor, AActor* Player) override;
};

/**
 * Knowledge (a door code, where a stash is): published as the knowledge event (default
 * Event.Knowledge.Learned) with these tags. A broken promise can teach a wrong one.
 */
UCLASS(meta = (DisplayName = "Teach"))
class SURVIVORS_API USurvivorReward_Teach : public USurvivorReward
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	FGameplayTagContainer Knowledge;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	FName KnowledgeEventTag = TEXT("Event.Knowledge.Learned");

	virtual void Grant_Implementation(USurvivorComponent* Survivor, AActor* Player) override;
};

/** More (or less) trust. */
UCLASS(meta = (DisplayName = "Change trust"))
class SURVIVORS_API USurvivorReward_Trust : public USurvivorReward
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	float Delta = 20.f;

	virtual void Grant_Implementation(USurvivorComponent* Survivor, AActor* Player) override;
};

/** Opens its hideout (and what is inside). */
UCLASS(meta = (DisplayName = "Open the hideout"))
class SURVIVORS_API USurvivorReward_OpenHideout : public USurvivorReward
{
	GENERATED_BODY()

public:
	virtual void Grant_Implementation(USurvivorComponent* Survivor, AActor* Player) override;
};

/** Leaves (flees with the goods, evacuates). */
UCLASS(meta = (DisplayName = "Leave"))
class SURVIVORS_API USurvivorReward_Leave : public USurvivorReward
{
	GENERATED_BODY()

public:
	virtual void Grant_Implementation(USurvivorComponent* Survivor, AActor* Player) override;
};

/**
 * Any bus event, for what this plugin does not know: join the crew (Event.Crew.Arrived with a
 * crew profile as Payload), start a quest, unlock a shortcut...
 */
UCLASS(meta = (DisplayName = "Publish an event"))
class SURVIVORS_API USurvivorReward_PublishEvent : public USurvivorReward
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	FGameplayTag EventTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	FGameplayTagContainer AdditionalTags;

	/** None = the SurvivorId. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	FName Name;

	/** None = the survivor's Profile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	TObjectPtr<UObject> Payload = nullptr;

	virtual void Grant_Implementation(USurvivorComponent* Survivor, AActor* Player) override;
};

// ---------------------------------------------------------------------------------------------
// Deal
// ---------------------------------------------------------------------------------------------

/** One deal a survivor offers. Deals are offered in order, each once, except those that wait for a knowledge (OnceKnown). */
USTRUCT(BlueprintType)
struct SURVIVORS_API FSurvivorDeal
{
	GENERATED_BODY()

	/** Stable id (save). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	FName DealId;

	/** Short summary for a log or a widget ("Insulin for 200 credits"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	FText Summary;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	FSurvivorLine OfferLine;

	/** Null = a gift: completed the next time the player talks. */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Deal")
	TObjectPtr<USurvivorDealCondition> Condition = nullptr;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Deal")
	TArray<TObjectPtr<USurvivorReward>> Rewards;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	FSurvivorLine DoneLine;

	/** Not offered before the survivor trusts the player this much. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal", meta = (ClampMin = "0", ClampMax = "100"))
	float MinTrust = 0.f;

	/** Something that comes up during the game: not offered before the player knows this, and then before any other
	 *  deal (it needs MinTrust; meanwhile the others go on). None = an ordinary deal, in its turn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	FGameplayTag OnceKnown;

	/** Not offered any more once the player knows this: the matter is settled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	FGameplayTag UntilKnown;

	/** Trust gained once done. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	float TrustGain = 15.f;

	/** A dishonest survivor may break this promise (see the component's Honesty). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal|Lies")
	bool bCanBreakPromise = true;

	/** Given instead of Rewards when the promise is broken (counterfeit money, a wrong code...).
	 *  Empty = nothing. */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Deal|Lies")
	TArray<TObjectPtr<USurvivorReward>> BrokenRewards;

	/** Said instead of DoneLine when lying (empty = DoneLine: the liar thanks like anybody). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal|Lies")
	FSurvivorLine BrokenLine;
};
