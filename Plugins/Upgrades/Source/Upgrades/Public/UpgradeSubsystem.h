#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "UpgradeDefinition.h"
#include "UpgradeExtension.h"
#include "UpgradeSubsystem.generated.h"

class AActor;
class UItemDefinition;
struct FEventContext;

/** Why an upgrade or a recipe can or cannot be done now (workbench screen). */
UENUM(BlueprintType)
enum class EUpgradeOfferState : uint8
{
	Available,
	/** Not enough materials or money. */
	MissingMaterials,
	/** A required upgrade is missing, the station is not the right one, or an action is impossible now. */
	Locked,
	/** Being installed, or the workshop is already busy with another job. */
	Busy,
	/** Every rank installed. */
	Maxed,
	/** Schematic not found yet (only listed when asked for hidden offers). */
	Hidden
};

/** One material of a price, with what the user has. */
USTRUCT(BlueprintType)
struct UPGRADES_API FUpgradeMaterialStatus
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	TObjectPtr<UItemDefinition> Item = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	int32 Needed = 0;

	/** Inventories of the user and of the station, plus shared stocks. */
	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	int32 Owned = 0;
};

/** An upgrade's next rank or a recipe, as the workbench screen shows it. */
USTRUCT(BlueprintType)
struct UPGRADES_API FUpgradeOffer
{
	GENERATED_BODY()

	/** Set for an upgrade offer. */
	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	TObjectPtr<UUpgradeDefinition> Upgrade = nullptr;

	/** Set for a recipe offer. */
	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	TObjectPtr<UCraftRecipe> Recipe = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	EUpgradeOfferState State = EUpgradeOfferState::Locked;

	/** Short reason when not Available (empty otherwise). */
	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	FText Reason;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	int32 CurrentRank = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	int32 MaxRank = 0;

	/** What the next rank does (upgrade) or the recipe's description. */
	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	FText NextDescription;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	TArray<FUpgradeMaterialStatus> Materials;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	int32 Currency = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	int32 CurrencyOwned = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	float WorkHours = 0.f;

	/** 0..1 while the rank is being installed. */
	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	float WorkProgress01 = 0.f;

	FText GetDisplayName() const;
};

/** A rank paid for and being installed. */
USTRUCT(BlueprintType)
struct UPGRADES_API FUpgradeJob
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	FGameplayTag UpgradeId;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	int32 Rank = 0;

	/** Game clock seconds. */
	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	double RemainingSeconds = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrades")
	double TotalSeconds = 0.0;
};

USTRUCT()
struct UPGRADES_API FUpgradeSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FGameplayTag, int32> Ranks;

	UPROPERTY()
	FGameplayTagContainer Schematics;

	UPROPERTY()
	TArray<FUpgradeJob> Jobs;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnUpgradesChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnUpgradeInstalled, FGameplayTag, UpgradeId, int32, Rank);

/**
 * The player side's upgrades: installed ranks, jobs in progress, schematics learned. Saved (global
 * record "Upgrades"). Pays prices from the user's inventories, then the station's storage, then the
 * shared stocks of extensions. Applies the upgrades to every actor carrying a UUpgradeReceiverComponent
 * through the extensions (bridges). Console: upgrade.list, upgrade.give, upgrade.learn, upgrade.reset.
 */
UCLASS()
class UPGRADES_API UUpgradeSubsystem : public UGameInstanceSubsystem, public ISaveable, public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Null outside a game. */
	static UUpgradeSubsystem* Get(const UObject* WorldContextObject);

	// ---- Catalog ----

	UFUNCTION(BlueprintPure, Category = "Upgrades")
	TArray<UUpgradeDefinition*> GetUpgrades() const;

	UFUNCTION(BlueprintPure, Category = "Upgrades")
	TArray<UCraftRecipe*> GetRecipes() const;

	UFUNCTION(BlueprintPure, Category = "Upgrades")
	UUpgradeDefinition* FindUpgrade(FGameplayTag UpgradeId) const;

	UFUNCTION(BlueprintPure, Category = "Upgrades")
	UCraftRecipe* FindRecipe(FGameplayTag RecipeId) const;

	/** Adds an upgrade at runtime (generated, DLC...). */
	UFUNCTION(BlueprintCallable, Category = "Upgrades")
	void RegisterUpgrade(UUpgradeDefinition* Upgrade);

	UFUNCTION(BlueprintCallable, Category = "Upgrades")
	void RegisterRecipe(UCraftRecipe* Recipe);

	// ---- State ----

	/** Installed ranks (0 = none). */
	UFUNCTION(BlueprintPure, Category = "Upgrades")
	int32 GetRank(FGameplayTag UpgradeId) const;

	UFUNCTION(BlueprintPure, Category = "Upgrades")
	bool IsInstalled(FGameplayTag UpgradeId) const { return GetRank(UpgradeId) > 0; }

	/** A rank of this upgrade is being installed. */
	UFUNCTION(BlueprintPure, Category = "Upgrades")
	bool IsBeingInstalled(FGameplayTag UpgradeId) const;

	UFUNCTION(BlueprintPure, Category = "Upgrades")
	TArray<FUpgradeJob> GetJobs() const { return Jobs; }

	/** True if an installed rank grants Tag (or one of its children). */
	UFUNCTION(BlueprintPure, Category = "Upgrades")
	bool HasGrantedTag(FGameplayTag Tag) const;

	/** (Base + adds) * multipliers of every installed rank changing Stat for Subject (null = any gear). */
	UFUNCTION(BlueprintPure, Category = "Upgrades")
	float GetStatValue(FGameplayTag Stat, float Base, const UObject* Subject = nullptr) const;

	// ---- Schematics ----

	/** True if it was new. */
	UFUNCTION(BlueprintCallable, Category = "Upgrades|Schematics")
	bool LearnSchematic(FGameplayTag Schematic);

	UFUNCTION(BlueprintPure, Category = "Upgrades|Schematics")
	bool IsSchematicKnown(FGameplayTag Schematic) const;

	/** Learns the schematics of every plan item (Schematic fragment) in User's inventories. Returns how many were new. */
	UFUNCTION(BlueprintCallable, Category = "Upgrades|Schematics")
	int32 LearnSchematicsCarriedBy(AActor* User);

	// ---- Offers (what the workbench screen lists) ----

	UFUNCTION(BlueprintPure, Category = "Upgrades|Workbench")
	FUpgradeOffer GetUpgradeOffer(UUpgradeDefinition* Upgrade, AActor* User, AActor* Station) const;

	UFUNCTION(BlueprintPure, Category = "Upgrades|Workbench")
	FUpgradeOffer GetRecipeOffer(UCraftRecipe* Recipe, AActor* User, AActor* Station) const;

	/** Every upgrade for this station, sorted by group then order. Hidden ones (schematic missing) only if asked. */
	UFUNCTION(BlueprintPure, Category = "Upgrades|Workbench")
	TArray<FUpgradeOffer> GetUpgradeOffers(AActor* User, AActor* Station, bool bIncludeHidden = false) const;

	UFUNCTION(BlueprintPure, Category = "Upgrades|Workbench")
	TArray<FUpgradeOffer> GetRecipeOffers(AActor* User, AActor* Station, bool bIncludeHidden = false) const;

	/** Items User (or the station's storage) holds that can be salvaged. */
	UFUNCTION(BlueprintPure, Category = "Upgrades|Workbench")
	TArray<UItemDefinition*> GetSalvageableItems(AActor* User, AActor* Station) const;

	// ---- Doing it ----

	/** Pays the next rank and installs it (at once, or after its work hours). False with a reason otherwise. */
	UFUNCTION(BlueprintCallable, Category = "Upgrades|Workbench")
	bool BuyUpgrade(UUpgradeDefinition* Upgrade, AActor* User, AActor* Station, FText& OutReason);

	UFUNCTION(BlueprintCallable, Category = "Upgrades|Workbench")
	bool CraftRecipe(UCraftRecipe* Recipe, AActor* User, AActor* Station, FText& OutReason);

	/** Takes apart one unit of Item (user first, then station storage) and gives its yield. */
	UFUNCTION(BlueprintCallable, Category = "Upgrades|Workbench")
	bool SalvageItem(UItemDefinition* Item, AActor* User, AActor* Station, FText& OutReason);

	/** Units of Item usable at Station by User (inventories + station storage + shared stocks). */
	UFUNCTION(BlueprintPure, Category = "Upgrades|Workbench")
	int32 CountMaterial(const UItemDefinition* Item, AActor* User, AActor* Station) const;

	// ---- Gear that receives upgrades ----

	void RegisterReceiver(AActor* Actor);
	void UnregisterReceiver(AActor* Actor);

	/** Applies the upgrades again on every receiver (after gear changed hands...). */
	UFUNCTION(BlueprintCallable, Category = "Upgrades")
	void ReapplyAll();

	/** Applies the upgrades on one actor now. */
	UFUNCTION(BlueprintCallable, Category = "Upgrades")
	void ApplyTo(AActor* Actor);

	// ---- Debug ----

	/** Sets a rank without paying (console upgrade.give). */
	UFUNCTION(BlueprintCallable, Category = "Upgrades|Debug")
	void SetRank(FGameplayTag UpgradeId, int32 Rank);

	/** Finishes every job in progress now (console upgrade.finish). */
	UFUNCTION(BlueprintCallable, Category = "Upgrades|Debug")
	void FinishAllJobs();

	/** Forgets every rank, job and schematic. */
	UFUNCTION(BlueprintCallable, Category = "Upgrades|Debug")
	void ResetAll();

	/** Any change: rank, job, schematic. Workbench screens refresh on it. */
	UPROPERTY(BlueprintAssignable, Category = "Upgrades")
	FOnUpgradesChanged OnUpgradesChanged;

	UPROPERTY(BlueprintAssignable, Category = "Upgrades")
	FOnUpgradeInstalled OnUpgradeInstalled;

	template <typename T>
	T* FindExtension() const
	{
		for (UUpgradeExtension* Extension : Extensions)
		{
			if (T* Typed = Cast<T>(Extension))
			{
				return Typed;
			}
		}
		return nullptr;
	}

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

	//~ FTickableGameObject (jobs follow the game clock)
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }
	virtual bool IsTickableInEditor() const override { return false; }

private:
	void BuildCatalog();
	void CreateExtensions();
	void ListenToKnowledge();

	bool CheckRequirements(const FGameplayTag& Schematic, const FGameplayTagContainer& RequiredUpgrades,
		const FGameplayTagContainer& RequiredStations, const AActor* Station, FUpgradeOffer& Offer) const;
	void FillPrice(const FUpgradePrice& Price, AActor* User, AActor* Station, FUpgradeOffer& Offer) const;
	bool HasRoomFor(const TArray<FUpgradeItemAmount>& Items, AActor* User, AActor* Station) const;
	bool Pay(const FUpgradePrice& Price, AActor* User, AActor* Station);
	int32 TakeMaterial(UItemDefinition* Item, int32 Count, AActor* User, AActor* Station);
	void GiveItems(const TArray<FUpgradeItemAmount>& Items, AActor* User, AActor* Station);
	FGameplayTag ResolveCurrency(const FUpgradePrice& Price) const;
	int32 GetCurrencyBalance(const AActor* User, FGameplayTag Currency) const;

	void InstallRank(FGameplayTag UpgradeId, int32 Rank, AActor* Station);
	void Publish(FGameplayTag EventTag, AActor* Sender, AActor* Instigator, FGameplayTag Detail, float Magnitude, UObject* Payload = nullptr) const;
	double GetClockSeconds() const;
	bool IsWorkshopBusy() const;
	void NotifyChanged();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UUpgradeDefinition>> Upgrades;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UCraftRecipe>> Recipes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UUpgradeExtension>> Extensions;

	TMap<FGameplayTag, int32> Ranks;
	FGameplayTagContainer Schematics;
	TArray<FUpgradeJob> Jobs;

	TArray<TWeakObjectPtr<AActor>> Receivers;

	/** Game clock time at the last tick (jobs count down by its difference). */
	double LastClockSeconds = -1.0;

	FGameplayTag KnowledgeTag;
	FDelegateHandle KnowledgeHandle;
};
