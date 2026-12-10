#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "ServiceSubsystem.generated.h"

class UServiceAutomatonComponent;
class UServiceMessComponent;
class UServiceSpotComponent;
struct FEventContext;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnServiceAutomatonRegistered, UServiceAutomatonComponent*);

/** Which zone a location is in (set by a zone bridge). */
using FServiceZoneResolver = TFunction<FGameplayTag(const FVector&)>;

/**
 * Every service automaton, spot and mess of the level, and the bus commands
 * (Event.Service.Command.*). Bridges hook in here: OnAutomatonRegistered (set the power of new
 * automata) and SetZoneResolver (which zone a walking robot stands in).
 */
UCLASS()
class SERVICEAUTOMATA_API UServiceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UServiceSubsystem* Get(const UObject* WorldContextObject);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	// --- Registry (called by the components) ---
	void RegisterAutomaton(UServiceAutomatonComponent* Automaton);
	void UnregisterAutomaton(UServiceAutomatonComponent* Automaton);
	void RegisterSpot(UServiceSpotComponent* Spot);
	void UnregisterSpot(UServiceSpotComponent* Spot);
	void RegisterMess(UServiceMessComponent* Mess);
	void UnregisterMess(UServiceMessComponent* Mess);

	UFUNCTION(BlueprintPure, Category = "Service")
	TArray<UServiceAutomatonComponent*> GetAutomata() const;

	/** Nearest automaton with Role (any automaton if Role is empty). */
	UFUNCTION(BlueprintPure, Category = "Service")
	UServiceAutomatonComponent* FindAutomaton(FGameplayTag Role, FVector Near, bool bPoweredOnly = true) const;

	/** A spot of SpotTag (child tags match): the nearest, or one at random. */
	UFUNCTION(BlueprintPure, Category = "Service")
	UServiceSpotComponent* FindSpot(FGameplayTag SpotTag, FVector Near, bool bRandom = false, float MaxDistance = 0.f) const;

	/** Nearest dirty mess within MaxDistance (0 = any) not claimed by another automaton. */
	UFUNCTION(BlueprintPure, Category = "Service")
	UServiceMessComponent* FindNearestMess(FVector Near, float MaxDistance, const UServiceAutomatonComponent* For) const;

	UFUNCTION(BlueprintPure, Category = "Service")
	int32 CountDirtyMesses() const;

	/**
	 * Sends a command to the automata having one of Roles (empty = all) within Radius of Location
	 * (0 = anywhere). Command = Event.Service.Command.Request / Malfunction / Reboot.
	 * Returns how many automata accepted it.
	 */
	UFUNCTION(BlueprintCallable, Category = "Service")
	int32 SendCommand(FGameplayTag Command, FName RequestId, FGameplayTagContainer Roles, FVector Location, float Radius = 0.f, AActor* Requester = nullptr);

	// --- Zones (bridges) ---
	/** Set by a zone bridge: which zone a location is in. */
	void SetZoneResolver(FServiceZoneResolver InResolver) { ZoneResolver = MoveTemp(InResolver); }
	void ClearZoneResolver() { ZoneResolver = nullptr; }
	FGameplayTag ResolveZone(const FVector& Location) const;

	/** A new automaton started (power bridges set its mains here). */
	FOnServiceAutomatonRegistered OnAutomatonRegistered;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	TArray<TWeakObjectPtr<UServiceAutomatonComponent>> Automata;
	TArray<TWeakObjectPtr<UServiceSpotComponent>> Spots;
	TArray<TWeakObjectPtr<UServiceMessComponent>> Messes;
	FServiceZoneResolver ZoneResolver;
	FDelegateHandle CommandHandle;

	void HandleCommand(const FEventContext& Context);
};
