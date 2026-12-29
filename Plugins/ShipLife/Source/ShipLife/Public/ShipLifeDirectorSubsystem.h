#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "ShipLifeDirectorSubsystem.generated.h"

class AShipLifeMarker;
class APawn;
class UShipLifeEventDefinition;
class UShipLifeSubsystem;
struct FEventContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShipLifeEventPlayed, UShipLifeEventDefinition*, Event, AShipLifeMarker*, Marker);

/**
 * Plays the living ship's small events. Every Interval seconds it picks, by weight, an event
 * whose state query matches the ship's state tags, is off cooldown and under its run limit, and
 * that finds a free marker (tags, distance, visibility); then it runs its actions.
 *
 * Ship state tags: refcounted, fed by the bus (tension band, pacing phase, active incidents,
 * all optional) and by anyone through AddStateTag / RemoveStateTag.
 */
UCLASS()
class SHIPLIFE_API UShipLifeDirectorSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UShipLifeDirectorSubsystem* Get(const UObject* WorldContext);

	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Plays an event now (ignores weight and interval; respects its limits unless bForce). */
	UFUNCTION(BlueprintCallable, Category = "Ship Life")
	bool TriggerEvent(UShipLifeEventDefinition* Event, AShipLifeMarker* AtMarker = nullptr, bool bForce = false);

	/** Picks and plays a random event now. */
	UFUNCTION(BlueprintCallable, Category = "Ship Life")
	bool TriggerRandomEvent();

	/** Adds events for this world (a level's own set). */
	UFUNCTION(BlueprintCallable, Category = "Ship Life")
	void AddEvents(const TArray<UShipLifeEventDefinition*>& InEvents);

	UFUNCTION(BlueprintCallable, Category = "Ship Life")
	void SetPaused(bool bInPaused) { bPaused = bInPaused; }

	UFUNCTION(BlueprintCallable, Category = "Ship Life")
	void AddStateTag(FGameplayTag Tag);

	UFUNCTION(BlueprintCallable, Category = "Ship Life")
	void RemoveStateTag(FGameplayTag Tag);

	UFUNCTION(BlueprintPure, Category = "Ship Life")
	const FGameplayTagContainer& GetStateTags() const { return StateTags; }

	/** Why an event cannot play now (empty = it can). */
	FString ExplainBlocked(const UShipLifeEventDefinition* Event) const;

	const TArray<TObjectPtr<UShipLifeEventDefinition>>& GetEvents() const { return Events; }

	UPROPERTY(BlueprintAssignable, Category = "Ship Life")
	FOnShipLifeEventPlayed OnEventPlayed;

	void RegisterMarker(AShipLifeMarker* Marker);
	void UnregisterMarker(AShipLifeMarker* Marker);

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UShipLifeEventDefinition>> Events;

	TArray<TWeakObjectPtr<AShipLifeMarker>> Markers;
	TMap<FGameplayTag, int32> StateCounts;
	FGameplayTagContainer StateTags;
	/** Tags each running incident added (incident id = FEventContext::Name). */
	TMap<FName, FGameplayTagContainer> IncidentTags;
	TMap<FName, double> LastPlayed;
	TArray<TPair<FGameplayTag, FDelegateHandle>> BusHandles;

	/** Single-valued state groups fed by the bus (band, phase): parent tag -> current value. */
	TMap<FGameplayTag, FGameplayTag> ExclusiveState;

	float NextEventIn = 0.f;
	bool bPaused = false;
	bool bStarted = false;

	UShipLifeSubsystem* GetMemory() const;
	APawn* GetListener(FVector& OutViewLocation, FRotator& OutViewRotation) const;
	bool CanPlay(const UShipLifeEventDefinition& Event, FString* OutReason) const;
	AShipLifeMarker* FindMarker(const UShipLifeEventDefinition& Event, const FVector& ViewLocation, const FRotator& ViewRotation, APawn* Listener) const;
	bool IsVisibleFrom(const FVector& Point, const FVector& ViewLocation, const FRotator& ViewRotation, const AActor* Ignore, const AActor* Ignore2) const;
	void Play(const UShipLifeEventDefinition& Event, AShipLifeMarker* Marker, APawn* Listener, const FVector& ViewLocation);
	void ScheduleNext();
	void SetExclusiveState(const FGameplayTag& Group, const FGameplayTag& Value);
	void SubscribeBus();
	void SetIncidentTags(FName IncidentId, const FGameplayTagContainer& Tags);
};
