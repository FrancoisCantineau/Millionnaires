#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "ZeroGravityTypes.h"
#include "ZeroGravitySubsystem.generated.h"

class AZeroGravityVolume;
class UZeroGravityPropComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnZeroGravityAreaStateChanged, AZeroGravityVolume*, Volume, EZeroGravityState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnZeroGravityWeightlessChanged, AZeroGravityVolume*, Volume, bool, bWeightless);

/** One state request: Source asks for State on Area (empty = whole world). */
USTRUCT(BlueprintType)
struct ZEROGRAVITY_API FZeroGravityAreaRequest
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Zero Gravity")
	FGameplayTag Area;

	UPROPERTY(BlueprintReadOnly, Category = "Zero Gravity")
	FName Source;

	UPROPERTY(BlueprintReadOnly, Category = "Zero Gravity")
	EZeroGravityState State = EZeroGravityState::Normal;
};

/**
 * Gravity of every area of the level.
 *
 * Anyone may ask for a state on an area tag (SetAreaState) under its own Source name: an incident
 * bridge, a script, a mission, the console. Areas are hierarchical (a request on Zone.Quarter
 * reaches a volume tagged Zone.Quarter.Deck2) and the worst request wins (Off > Unstable > Normal),
 * so two sources never fight: each one only clears its own requests.
 *
 * Requests are not saved: whoever makes them restores them (the incident bridge re-applies the
 * saved incidents). Console: gravity.set, gravity.clear, gravity.list.
 */
UCLASS()
class ZEROGRAVITY_API UZeroGravitySubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Shortcut for C++ callers. Null outside a game world. */
	static UZeroGravitySubsystem* Get(const UObject* WorldContextObject);

	// ---- Requests ----

	/** Source asks for State on Area (empty = everywhere; Source None = "Default"). Replaces Source's previous request on that exact Area. */
	UFUNCTION(BlueprintCallable, Category = "Zero Gravity", meta = (AutoCreateRefTerm = "Area"))
	void SetAreaState(const FGameplayTag& Area, EZeroGravityState State, FName Source = NAME_None);

	/** Removes Source's request on that exact Area. */
	UFUNCTION(BlueprintCallable, Category = "Zero Gravity", meta = (AutoCreateRefTerm = "Area"))
	void ClearAreaState(const FGameplayTag& Area, FName Source = NAME_None);

	/** Removes every request of Source. */
	UFUNCTION(BlueprintCallable, Category = "Zero Gravity")
	void ClearSource(FName Source);

	/** Removes every request (volumes go back to their DefaultState). */
	UFUNCTION(BlueprintCallable, Category = "Zero Gravity")
	void ClearAll();

	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	TArray<FZeroGravityAreaRequest> GetRequests() const { return Requests; }

	// ---- Reading ----

	/** Gravity multiplier at Location: the lowest of the volumes containing it, 1 outside any. */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	float GetGravityScaleAt(FVector Location) const;

	/** True if Location is in a weightless volume. */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	bool IsWeightlessAt(FVector Location) const;

	/** The volume containing Location with the lowest gravity, or null. */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	AZeroGravityVolume* FindVolumeAt(FVector Location) const;

	/** Volumes whose area is Area or one of its children (every volume if Area is empty). */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity", meta = (AutoCreateRefTerm = "Area"))
	TArray<AZeroGravityVolume*> GetVolumes(const FGameplayTag& Area) const;

	/** The state a volume should have now: its DefaultState and every matching request, worst first. */
	EZeroGravityState ComputeStateFor(const AZeroGravityVolume* Volume) const;

	/** A volume's state changed (Unstable cycles do not fire this, only Event.Gravity.Lost / Restored). */
	UPROPERTY(BlueprintAssignable, Category = "Zero Gravity")
	FOnZeroGravityAreaStateChanged OnAreaStateChanged;

	/** A volume became weightless or got its gravity back (Unstable cycles included). */
	UPROPERTY(BlueprintAssignable, Category = "Zero Gravity")
	FOnZeroGravityWeightlessChanged OnWeightlessChanged;

	// ---- Called by the volumes and props ----

	void RegisterVolume(AZeroGravityVolume* Volume);
	void UnregisterVolume(AZeroGravityVolume* Volume);
	void RegisterProp(UZeroGravityPropComponent* Prop);
	void UnregisterProp(UZeroGravityPropComponent* Prop);

	/** Props registered inside Volume. */
	void GetPropsInside(const AZeroGravityVolume* Volume, TArray<UZeroGravityPropComponent*>& OutProps) const;

	void NotifyStateChanged(AZeroGravityVolume* Volume, EZeroGravityState NewState);
	void NotifyWeightlessChanged(AZeroGravityVolume* Volume, bool bWeightless);
	void NotifyWarning(AZeroGravityVolume* Volume);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Re-applies the computed state to every volume whose state changed. */
	void RefreshVolumes();

	void PublishAreaEvent(const FGameplayTag& EventTag, AZeroGravityVolume* Volume, float Magnitude) const;

	TArray<FZeroGravityAreaRequest> Requests;
	TArray<TWeakObjectPtr<AZeroGravityVolume>> Volumes;
	TArray<TWeakObjectPtr<UZeroGravityPropComponent>> Props;
};
