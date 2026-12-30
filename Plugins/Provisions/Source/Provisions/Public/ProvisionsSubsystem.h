#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "ProvisionsTypes.h"
#include "ProvisionsSubsystem.generated.h"

class UGameClockSubsystem;

DECLARE_LOG_CATEGORY_EXTERN(LogProvisions, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRationsChanged, ERationLevel, NewLevel);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCrewHungerChanged, float, Hunger01, ECrewHungerStage, Stage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnProvisionsRestored);

/** Days game days went by: whoever stores food removes what GetSpoiled says. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnProvisionsSpoilStep, float /*Days*/);
/** Units of a resource in the stores of the group. */
DECLARE_DELEGATE_RetVal_OneParam(float, FProvisionsStock, FGameplayTag /*Resource*/);
/** Days the stores last with the portions of now, -1 if nobody eats. */
DECLARE_DELEGATE_RetVal(float, FProvisionsDaysLeft);

/**
 * What it costs to feed a group of people.
 *
 * - SPOILING: rules per resource (share lost per day, in the cold or not) and cold zones that need
 *   power. This owns no stock: at each step it tells whoever stores food how long went by.
 * - RATIONS: full, reduced or minimal portions, chosen by whoever commands.
 * - HUNGER of the group (0..1): rises with every short day (ReportDay), falls with full ones.
 *   What it does to people (fear, mistakes) belongs to bridges, which read GetCrewHunger01.
 * Steps on the game clock. Saved (global record "Provisions"). Event bus: Event.Provisions.*.
 * Console: food.status, food.rations, food.hunger, food.spoil.
 */
UCLASS()
class PROVISIONS_API UProvisionsSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Shortcut for C++ callers. Null outside a game. */
	static UProvisionsSubsystem* Get(const UObject* WorldContextObject);

	// ---- Rations ----

	UFUNCTION(BlueprintCallable, Category = "Provisions")
	void SetRations(ERationLevel NewLevel);

	UFUNCTION(BlueprintPure, Category = "Provisions")
	ERationLevel GetRations() const { return Rations; }

	/** Share of a full ration at Level. */
	UFUNCTION(BlueprintPure, Category = "Provisions")
	static float GetPortion(ERationLevel Level);

	// ---- Hunger ----

	/** A day went by: Eaten01 = share of a full ration everyone had. */
	UFUNCTION(BlueprintCallable, Category = "Provisions")
	void ReportDay(float Eaten01);

	UFUNCTION(BlueprintPure, Category = "Provisions")
	float GetCrewHunger01() const { return CrewHunger01; }

	UFUNCTION(BlueprintPure, Category = "Provisions")
	ECrewHungerStage GetCrewHungerStage() const;

	/** Tests, scripts. */
	UFUNCTION(BlueprintCallable, Category = "Provisions")
	void SetCrewHunger(float NewHunger01);

	// ---- Spoiling ----

	/** Units lost out of Amount of Resource after Days. OutBecomes / OutUnits = what they turn into. */
	float GetSpoiled(const FGameplayTag& Resource, float Amount, bool bCold, float Days, FGameplayTag& OutBecomes, float& OutUnits) const;

	/** True if Zone keeps food cold right now: a cold zone that has power. */
	UFUNCTION(BlueprintPure, Category = "Provisions")
	bool IsCold(FGameplayTag Zone) const;

	/** Zones that are cold stores, with or without power. */
	UFUNCTION(BlueprintPure, Category = "Provisions")
	FGameplayTagContainer GetColdZones() const;

	UFUNCTION(BlueprintPure, Category = "Provisions")
	bool IsIgnored(FGameplayTag Zone) const;

	/** Source cuts (false) or gives back (true) the power of a cold zone. Not saved. bAnnounce: false for a
	 *  state that is not news (after a load). */
	UFUNCTION(BlueprintCallable, Category = "Provisions")
	void SetColdPower(FGameplayTag Zone, FName Source, bool bOn, bool bAnnounce = true);

	/** Whoever removed spoiled food says so: Event.Provisions.Spoiled once it adds up to a unit. */
	void ReportSpoiled(const FGameplayTag& Resource, float Units);

	FOnProvisionsSpoilStep OnSpoilStep;

	// ---- For dashboards (bound by whoever owns the stores) ----

	FProvisionsStock StockQuery;
	FProvisionsDaysLeft DaysLeftQuery;

	/** -1 when nobody knows. */
	UFUNCTION(BlueprintPure, Category = "Provisions")
	float GetStock(FGameplayTag Resource) const;

	UFUNCTION(BlueprintPure, Category = "Provisions")
	float GetDaysLeft() const;

	// ---- Events ----

	UPROPERTY(BlueprintAssignable, Category = "Provisions")
	FOnRationsChanged OnRationsChanged;

	UPROPERTY(BlueprintAssignable, Category = "Provisions")
	FOnCrewHungerChanged OnCrewHungerChanged;

	UPROPERTY(BlueprintAssignable, Category = "Provisions")
	FOnProvisionsRestored OnRestored;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	void ScheduleNextStep();
	void Publish(const FGameplayTag& EventTag, const FGameplayTag& Detail, float Magnitude) const;

	ERationLevel Rations = ERationLevel::Full;
	float CrewHunger01 = 0.f;

	/** Cold zone -> who cut its power. */
	TMap<FGameplayTag, TSet<FName>> ColdCuts;
	/** Spoiled units not announced yet. */
	TMap<FGameplayTag, float> SpoiledSinceNews;

	TWeakObjectPtr<UGameClockSubsystem> Clock;
	int32 StepHandle = 0;
};
