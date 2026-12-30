#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "HydroponicsTypes.h"
#include "HydroponicsSubsystem.generated.h"

class UGameClockSubsystem;

DECLARE_LOG_CATEGORY_EXTERN(LogHydroponics, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHydroFarmChanged, FGameplayTag, Zone);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHydroRestored);

/** Units of Produce ready in Zone went up (a bed ripened) or down. bTakenOutside: ReduceRipe did it. */
DECLARE_MULTICAST_DELEGATE_FourParams(FOnHydroRipeUnitsChanged, FGameplayTag /*Zone*/, FGameplayTag /*Produce*/, float /*Delta*/, bool /*bTakenOutside*/);
DECLARE_MULTICAST_DELEGATE_FourParams(FHydroWeeded, FGameplayTag /*Zone*/, int32 /*BedsCleared*/, bool /*bWholeFarm*/, AActor* /*Worker*/);
/** Gives Units of Produce to Harvester. Returns how many it could take. */
DECLARE_DELEGATE_RetVal_ThreeParams(int32, FHydroGiveProduce, AActor* /*Harvester*/, FGameplayTag /*Produce*/, int32 /*Units*/);
/** Takes what Worker carries that can feed crops, up to MaxCompost units. Returns the compost units taken. */
DECLARE_DELEGATE_RetVal_TwoParams(float, FHydroTakeCompost, AActor* /*Worker*/, float /*MaxCompost*/);
/** The same, only counting. */
DECLARE_DELEGATE_RetVal_OneParam(float, FHydroCountCompost, const AActor* /*Worker*/);

/**
 * The farms of the game: beds that grow food as long as somebody looks after them.
 *
 * - A farm starts stopped (settings): StartFarm turns pumps and lights on and plants the beds.
 * - Growing needs LIGHT (power), WATER (a tank the pumps fill, that lasts a while without them) and
 *   NUTRIENTS (used up by the crops, given back with compost). An INFESTATION slows it, then kills.
 *   Without water or light the crops get sick, then die: a dead bed must be cleared.
 * - Ripe beds wait a while, then wither. A harvested bed is planted again with the farm's next crop.
 * - Whoever knows the world says so, under its own source name: SetPower, SetWaterSupply,
 *   SetInfestation (bridges; not saved, given again after a load).
 * - Works with or without placed actors (AHydroponicBed, AHydroponicControlPanel).
 * Steps on the game clock. Saved (global record "Hydroponics"). Event bus: Event.Hydroponics.*.
 * Console: hydro.list, hydro.start, hydro.advance, hydro.feed, hydro.crop, hydro.ripen.
 */
UCLASS()
class HYDROPONICS_API UHydroponicsSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Shortcut for C++ callers. Null outside a game. */
	static UHydroponicsSubsystem* Get(const UObject* WorldContextObject);

	// ---- Reading ----

	UFUNCTION(BlueprintPure, Category = "Hydroponics")
	TArray<FGameplayTag> GetFarmZones() const;

	UFUNCTION(BlueprintPure, Category = "Hydroponics")
	bool GetFarm(FGameplayTag Zone, FHydroFarm& OutFarm) const;

	UFUNCTION(BlueprintPure, Category = "Hydroponics")
	bool GetReport(FGameplayTag Zone, FHydroFarmReport& OutReport) const;

	UFUNCTION(BlueprintPure, Category = "Hydroponics")
	bool GetBed(FGameplayTag Zone, int32 BedIndex, FHydroBed& OutBed) const;

	UFUNCTION(BlueprintPure, Category = "Hydroponics")
	static bool GetCrop(FName CropId, FHydroCrop& OutCrop);

	/** Name of a crop: game text Hydroponics.Crop.<Id>, else its Display Name, else its id. */
	UFUNCTION(BlueprintPure, Category = "Hydroponics")
	static FText GetCropName(FName CropId);

	UFUNCTION(BlueprintPure, Category = "Hydroponics")
	bool HasTrouble(FGameplayTag Zone, EHydroTrouble Trouble) const;

	// ---- Working on it ----

	/** Pumps and lights on, empty beds planted. False if it already runs, or without power. */
	UFUNCTION(BlueprintCallable, Category = "Hydroponics", meta = (DefaultToSelf = "Instigator"))
	bool StartFarm(FGameplayTag Zone, AActor* Instigator = nullptr);

	UFUNCTION(BlueprintPure, Category = "Hydroponics")
	bool CanStart(FGameplayTag Zone) const;

	/** What is planted from now on in the beds that become free. */
	UFUNCTION(BlueprintCallable, Category = "Hydroponics")
	bool SetNextCrop(FGameplayTag Zone, FName CropId);

	/** Picks a ripe bed. Gives the units to Harvester when somebody knows how (GiveProduce); what it cannot carry
	 *  stays on the bed. Returns the units picked. */
	UFUNCTION(BlueprintCallable, Category = "Hydroponics")
	int32 Harvest(FGameplayTag Zone, int32 BedIndex, AActor* Harvester);

	/** Clears a dead bed and plants it again. */
	UFUNCTION(BlueprintCallable, Category = "Hydroponics")
	bool ClearBed(FGameplayTag Zone, int32 BedIndex, AActor* Worker);

	/** Adds nutrients worth Compost units. Returns the compost really used. */
	UFUNCTION(BlueprintCallable, Category = "Hydroponics")
	float Feed(FGameplayTag Zone, float Compost, AActor* Worker = nullptr);

	/** Feeds with what Worker carries. Returns the compost used. */
	UFUNCTION(BlueprintCallable, Category = "Hydroponics")
	float FeedFromWorker(FGameplayTag Zone, AActor* Worker);

	/** Compost units Worker carries (0 if nobody counts them). */
	UFUNCTION(BlueprintPure, Category = "Hydroponics")
	float CountCarriedCompost(const AActor* Worker) const;

	/** A round of care: every dead bed cleared and planted, then fed with Compost units. */
	UFUNCTION(BlueprintCallable, Category = "Hydroponics")
	float Tend(FGameplayTag Zone, float Compost, AActor* Worker = nullptr);

	/** Takes health off every growing bed (fire, vacuum). */
	UFUNCTION(BlueprintCallable, Category = "Hydroponics")
	void DamageCrops(FGameplayTag Zone, float Health01);

	/** Ripe units of Produce brought down to MaxUnits: somebody else took them. */
	void ReduceRipe(FGameplayTag Zone, FGameplayTag Produce, float MaxUnits);

	UFUNCTION(BlueprintPure, Category = "Hydroponics")
	float GetRipeUnits(FGameplayTag Zone, FGameplayTag Produce) const;

	// ---- The world around (bridges) ----

	/** Source cuts (false) or gives back (true) the power of a farm. On unless a source cuts it. */
	UFUNCTION(BlueprintCallable, Category = "Hydroponics|Conditions")
	void SetPower(FGameplayTag Zone, FName Source, bool bOn);

	UFUNCTION(BlueprintCallable, Category = "Hydroponics|Conditions")
	void SetWaterSupply(FGameplayTag Zone, FName Source, bool bOn);

	/** The highest level given by the sources counts. */
	UFUNCTION(BlueprintCallable, Category = "Hydroponics|Conditions")
	void SetInfestation(FGameplayTag Zone, FName Source, float Level01);

	// Who knows what people carry (a bridge). Without one, a harvest only empties the bed.
	FHydroGiveProduce GiveProduce;
	FHydroTakeCompost TakeCompost;
	FHydroCountCompost CountCompost;

	// ---- Time, debug ----

	/** Lets Hours pass at once. */
	UFUNCTION(BlueprintCallable, Category = "Hydroponics")
	void Simulate(float Hours);

	/** Every growing bed of the zone ripe now (tests). */
	UFUNCTION(BlueprintCallable, Category = "Hydroponics")
	void RipenAll(FGameplayTag Zone);

	UFUNCTION(BlueprintCallable, Category = "Hydroponics")
	void ResetFarms();

	// ---- Events ----

	/** Anything about a farm changed (also at each step while it grows). */
	UPROPERTY(BlueprintAssignable, Category = "Hydroponics")
	FOnHydroFarmChanged OnFarmChanged;

	/** A save was loaded, or a new game started. */
	UPROPERTY(BlueprintAssignable, Category = "Hydroponics")
	FOnHydroRestored OnRestored;

	FOnHydroRipeUnitsChanged OnRipeUnitsChanged;

	/** Hands in the beds: a dead bed was cleared, or the whole farm was tended (what else grows there is pulled out too). */
	FHydroWeeded OnWeeded;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	/** What bridges say about a farm. Not saved. */
	struct FConditions
	{
		TSet<FName> PowerCuts;
		TSet<FName> WaterCuts;
		TMap<FName, float> Infestations;
		/** Troubles already announced. */
		TSet<EHydroTrouble> Announced;

		float GetInfestation() const;
	};

	void BuildFromSettings();
	/** The farm of Zone, or of its closest parent. */
	FHydroFarm* FindFarm(const FGameplayTag& Zone);
	const FHydroFarm* FindFarm(const FGameplayTag& Zone) const;
	const FConditions& GetConditions(const FGameplayTag& FarmZone) const;

	void Plant(FHydroFarm& Farm, FHydroBed& Bed, bool bSpread = false) const;
	void StepFarm(FHydroFarm& Farm, float Hours);
	/** Growth speed 0..1. */
	float GetSpeed(const FHydroFarm& Farm) const;
	bool IsTroubled(const FHydroFarm& Farm, EHydroTrouble Trouble) const;
	/** bAnnounce false: remembers what is wrong without saying it (after a load). */
	void RefreshTroubles(const FHydroFarm& Farm, bool bAnnounce);

	void ScheduleNextStep();
	void Publish(const FGameplayTag& EventTag, const FGameplayTag& Zone, FName Crop = NAME_None, float Units = 0.f, AActor* Instigator = nullptr, const FGameplayTag& Extra = FGameplayTag()) const;

	TArray<FHydroFarm> Farms;
	TMap<FGameplayTag, FConditions> Conditions;

	TWeakObjectPtr<UGameClockSubsystem> Clock;
	int32 StepHandle = 0;
};
