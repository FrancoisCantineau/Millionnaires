#include "UpgradeSubsystem.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Core/GameplayEventContext.h"
#include "Event/GameplayEventBus.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "StructUtils/InstancedStruct.h"
#include "Text/GameTextSettings.h"
#include "Time/GameClockSubsystem.h"
#include "UObject/UObjectIterator.h"
#include "UpgradeExtension.h"
#include "UpgradeItemFragments.h"
#include "UpgradeSettings.h"
#include "UpgradeTags.h"
#include "UpgradeWorkbench.h"
#include "UpgradesLog.h"

#define LOCTEXT_NAMESPACE "Upgrades"

namespace UpgradeSubsystemPrivate
{
	bool IsInDiscoveryPaths(const FAssetData& Asset, const TArray<FDirectoryPath>& Paths)
	{
		if (Paths.IsEmpty())
		{
			return true;
		}
		const FString PackagePath = Asset.PackagePath.ToString();
		return Paths.ContainsByPredicate([&PackagePath](const FDirectoryPath& Dir)
		{
			return !Dir.Path.IsEmpty() && PackagePath.StartsWith(Dir.Path);
		});
	}

	TArray<UInventoryComponent*> GetStationInventories(const AActor* Station)
	{
		return Station ? UInventoryFunctionLibrary::GetActorInventories(Station) : TArray<UInventoryComponent*>();
	}

	int32 CountInInventories(const TArray<UInventoryComponent*>& Inventories, const UItemDefinition* Item)
	{
		int32 Total = 0;
		for (const UInventoryComponent* Inventory : Inventories)
		{
			Total += Inventory ? Inventory->GetItemCount(Item) : 0;
		}
		return Total;
	}

	int32 RoomInInventories(const TArray<UInventoryComponent*>& Inventories, const UItemDefinition* Item)
	{
		int32 Total = 0;
		for (const UInventoryComponent* Inventory : Inventories)
		{
			Total += Inventory ? Inventory->GetRoomFor(Item) : 0;
		}
		return Total;
	}

	FText ItemName(const UItemDefinition* Item)
	{
		return Item ? Item->DisplayName : FText::GetEmpty();
	}
}

FText FUpgradeOffer::GetDisplayName() const
{
	if (Upgrade)
	{
		return Upgrade->DisplayName;
	}
	return Recipe ? Recipe->DisplayName : FText::GetEmpty();
}

// ---------------------------------------------------------------------------------------------
// Lifetime
// ---------------------------------------------------------------------------------------------

void UUpgradeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Collection.InitializeDependency<UGameplayEventBus>();
	Collection.InitializeDependency<UGameClockSubsystem>();
	Super::Initialize(Collection);

	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("Upgrades"), this);
	}
	BuildCatalog();
	CreateExtensions();
	ListenToKnowledge();
	UE_LOG(LogUpgrades, Log, TEXT("%d upgrade(s), %d recipe(s), %d extension(s)."), Upgrades.Num(), Recipes.Num(), Extensions.Num());
}

void UUpgradeSubsystem::Deinitialize()
{
	if (KnowledgeHandle.IsValid())
	{
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UGameplayEventBus* Bus = GameInstance->GetSubsystem<UGameplayEventBus>())
			{
				Bus->Unsubscribe(KnowledgeTag, KnowledgeHandle);
			}
		}
		KnowledgeHandle.Reset();
	}
	for (UUpgradeExtension* Extension : Extensions)
	{
		if (Extension)
		{
			Extension->DeinitializeExtension();
		}
	}
	Extensions.Reset();
	Receivers.Reset();
	Super::Deinitialize();
}

UUpgradeSubsystem* UUpgradeSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UUpgradeSubsystem>() : nullptr;
}

void UUpgradeSubsystem::BuildCatalog()
{
	const UUpgradeSettings* Settings = GetDefault<UUpgradeSettings>();
	for (const TSoftObjectPtr<UUpgradeDefinition>& Soft : Settings->Upgrades)
	{
		RegisterUpgrade(Soft.LoadSynchronous());
	}
	for (const TSoftObjectPtr<UCraftRecipe>& Soft : Settings->Recipes)
	{
		RegisterRecipe(Soft.LoadSynchronous());
	}
	if (!Settings->bAutoDiscoverAssets)
	{
		return;
	}

	IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	TArray<FAssetData> Assets;
	AssetRegistry.GetAssetsByClass(UUpgradeDefinition::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
	for (const FAssetData& Asset : Assets)
	{
		if (UpgradeSubsystemPrivate::IsInDiscoveryPaths(Asset, Settings->DiscoveryPaths))
		{
			RegisterUpgrade(Cast<UUpgradeDefinition>(Asset.GetAsset()));
		}
	}
	Assets.Reset();
	AssetRegistry.GetAssetsByClass(UCraftRecipe::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
	for (const FAssetData& Asset : Assets)
	{
		if (UpgradeSubsystemPrivate::IsInDiscoveryPaths(Asset, Settings->DiscoveryPaths))
		{
			RegisterRecipe(Cast<UCraftRecipe>(Asset.GetAsset()));
		}
	}
}

void UUpgradeSubsystem::CreateExtensions()
{
	TSet<UClass*> Classes;
	for (TObjectIterator<UClass> It; It; ++It)
	{
		UClass* Class = *It;
		if (!Class->IsChildOf(UUpgradeExtension::StaticClass())
			|| Class->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists)
			|| Class->GetName().StartsWith(TEXT("SKEL_")) || Class->GetName().StartsWith(TEXT("REINST_")))
		{
			continue;
		}
		Classes.Add(Class);
	}
	for (const TSoftClassPtr<UUpgradeExtension>& Soft : GetDefault<UUpgradeSettings>()->ExtraExtensions)
	{
		UClass* Class = Soft.LoadSynchronous();
		if (Class && !Class->HasAnyClassFlags(CLASS_Abstract))
		{
			Classes.Add(Class);
		}
	}
	for (UClass* Class : Classes)
	{
		UUpgradeExtension* Extension = NewObject<UUpgradeExtension>(this, Class);
		Extensions.Add(Extension);
		Extension->InitializeExtension(this);
		UE_LOG(LogUpgrades, Log, TEXT("Extension %s ready."), *Class->GetName());
	}
}

void UUpgradeSubsystem::ListenToKnowledge()
{
	const UUpgradeSettings* Settings = GetDefault<UUpgradeSettings>();
	if (!Settings->bLearnFromKnowledgeEvents || Settings->KnowledgeLearnedEvent.IsNone())
	{
		return;
	}
	KnowledgeTag = FGameplayTag::RequestGameplayTag(Settings->KnowledgeLearnedEvent, false);
	UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!KnowledgeTag.IsValid() || !Bus)
	{
		return;
	}
	TWeakObjectPtr<UUpgradeSubsystem> WeakThis(this);
	KnowledgeHandle = Bus->SubscribeNative(KnowledgeTag, this, [WeakThis](const FEventContext& Context)
	{
		UUpgradeSubsystem* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}
		for (const FGameplayTag& Learned : Context.AdditionalTags)
		{
			// Only knowledge some upgrade or recipe waits for: the save stays small.
			const bool bUsed = Self->Upgrades.ContainsByPredicate([&Learned](const UUpgradeDefinition* U) { return U && U->Schematic == Learned; })
				|| Self->Recipes.ContainsByPredicate([&Learned](const UCraftRecipe* R) { return R && R->Schematic == Learned; });
			if (bUsed)
			{
				Self->LearnSchematic(Learned);
			}
		}
	});
}

// ---------------------------------------------------------------------------------------------
// Catalog and state
// ---------------------------------------------------------------------------------------------

TArray<UUpgradeDefinition*> UUpgradeSubsystem::GetUpgrades() const
{
	TArray<UUpgradeDefinition*> Result;
	for (UUpgradeDefinition* Upgrade : Upgrades)
	{
		Result.Add(Upgrade);
	}
	return Result;
}

TArray<UCraftRecipe*> UUpgradeSubsystem::GetRecipes() const
{
	TArray<UCraftRecipe*> Result;
	for (UCraftRecipe* Recipe : Recipes)
	{
		Result.Add(Recipe);
	}
	return Result;
}

UUpgradeDefinition* UUpgradeSubsystem::FindUpgrade(FGameplayTag UpgradeId) const
{
	for (UUpgradeDefinition* Upgrade : Upgrades)
	{
		if (Upgrade && Upgrade->UpgradeId == UpgradeId)
		{
			return Upgrade;
		}
	}
	return nullptr;
}

UCraftRecipe* UUpgradeSubsystem::FindRecipe(FGameplayTag RecipeId) const
{
	for (UCraftRecipe* Recipe : Recipes)
	{
		if (Recipe && Recipe->RecipeId == RecipeId)
		{
			return Recipe;
		}
	}
	return nullptr;
}

void UUpgradeSubsystem::RegisterUpgrade(UUpgradeDefinition* Upgrade)
{
	if (!Upgrade || Upgrades.Contains(Upgrade))
	{
		return;
	}
	if (!Upgrade->UpgradeId.IsValid() || FindUpgrade(Upgrade->UpgradeId))
	{
		UE_LOG(LogUpgrades, Warning, TEXT("%s ignored: its Upgrade Id is empty or already used."), *Upgrade->GetName());
		return;
	}
	Upgrades.Add(Upgrade);
}

void UUpgradeSubsystem::RegisterRecipe(UCraftRecipe* Recipe)
{
	if (!Recipe || Recipes.Contains(Recipe))
	{
		return;
	}
	if (!Recipe->RecipeId.IsValid() || FindRecipe(Recipe->RecipeId))
	{
		UE_LOG(LogUpgrades, Warning, TEXT("%s ignored: its Recipe Id is empty or already used."), *Recipe->GetName());
		return;
	}
	Recipes.Add(Recipe);
}

int32 UUpgradeSubsystem::GetRank(FGameplayTag UpgradeId) const
{
	const int32* Found = Ranks.Find(UpgradeId);
	return Found ? *Found : 0;
}

bool UUpgradeSubsystem::IsBeingInstalled(FGameplayTag UpgradeId) const
{
	return Jobs.ContainsByPredicate([&UpgradeId](const FUpgradeJob& Job) { return Job.UpgradeId == UpgradeId; });
}

bool UUpgradeSubsystem::HasGrantedTag(FGameplayTag Tag) const
{
	if (!Tag.IsValid())
	{
		return false;
	}
	for (const UUpgradeDefinition* Upgrade : Upgrades)
	{
		if (!Upgrade)
		{
			continue;
		}
		const int32 Rank = FMath::Min(GetRank(Upgrade->UpgradeId), Upgrade->Ranks.Num());
		for (int32 Index = 0; Index < Rank; ++Index)
		{
			if (Upgrade->Ranks[Index].GrantedTags.HasTag(Tag))
			{
				return true;
			}
		}
	}
	return false;
}

float UUpgradeSubsystem::GetStatValue(FGameplayTag Stat, float Base, const UObject* Subject) const
{
	if (!Stat.IsValid())
	{
		return Base;
	}
	float Add = 0.f;
	float Multiply = 1.f;
	for (const UUpgradeDefinition* Upgrade : Upgrades)
	{
		if (!Upgrade || !Upgrade->AppliesTo(Subject))
		{
			continue;
		}
		const int32 Rank = FMath::Min(GetRank(Upgrade->UpgradeId), Upgrade->Ranks.Num());
		for (int32 Index = 0; Index < Rank; ++Index)
		{
			for (const FUpgradeStatModifier& Modifier : Upgrade->Ranks[Index].Modifiers)
			{
				if (Modifier.Stat.MatchesTagExact(Stat))
				{
					Add += Modifier.Add;
					Multiply *= Modifier.Multiply;
				}
			}
		}
	}
	return (Base + Add) * Multiply;
}

// ---------------------------------------------------------------------------------------------
// Schematics
// ---------------------------------------------------------------------------------------------

bool UUpgradeSubsystem::LearnSchematic(FGameplayTag Schematic)
{
	if (!Schematic.IsValid() || Schematics.HasTagExact(Schematic))
	{
		return false;
	}
	Schematics.AddTag(Schematic);
	UE_LOG(LogUpgrades, Log, TEXT("Schematic learned: %s"), *Schematic.ToString());
	Publish(UpgradeTags::Event_Upgrade_SchematicLearned, nullptr, nullptr, Schematic, 0.f);
	NotifyChanged();
	return true;
}

bool UUpgradeSubsystem::IsSchematicKnown(FGameplayTag Schematic) const
{
	return !Schematic.IsValid() || Schematics.HasTagExact(Schematic);
}

int32 UUpgradeSubsystem::LearnSchematicsCarriedBy(AActor* User)
{
	int32 Learned = 0;
	for (UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(User))
	{
		if (!Inventory)
		{
			continue;
		}
		// Copy: consuming plans changes the slots.
		const TArray<FInventorySlot> Slots = Inventory->GetSlots();
		for (const FInventorySlot& Slot : Slots)
		{
			const UUpgradeSchematicFragment* Plan = (!Slot.IsEmpty() && Slot.ItemDef) ? Slot.ItemDef->FindFragment<UUpgradeSchematicFragment>() : nullptr;
			if (!Plan)
			{
				continue;
			}
			for (const FGameplayTag& Schematic : Plan->Schematics)
			{
				Learned += LearnSchematic(Schematic) ? 1 : 0;
			}
			if (Plan->bConsumeWhenLearned)
			{
				Inventory->RemoveItem(Slot.ItemDef, Slot.Quantity);
			}
		}
	}
	return Learned;
}

// ---------------------------------------------------------------------------------------------
// Offers
// ---------------------------------------------------------------------------------------------

bool UUpgradeSubsystem::CheckRequirements(const FGameplayTag& Schematic, const FGameplayTagContainer& RequiredUpgrades,
	const FGameplayTagContainer& RequiredStations, const AActor* Station, FUpgradeOffer& Offer) const
{
	if (!IsSchematicKnown(Schematic))
	{
		Offer.State = EUpgradeOfferState::Hidden;
		Offer.Reason = GameText::Get(TEXT("Upgrades.Reason.Schematic"), LOCTEXT("ReasonSchematic", "Plan not found yet"));
		return false;
	}
	for (const FGameplayTag& Required : RequiredUpgrades)
	{
		if (!IsInstalled(Required))
		{
			const UUpgradeDefinition* RequiredUpgrade = FindUpgrade(Required);
			Offer.State = EUpgradeOfferState::Locked;
			Offer.Reason = FText::Format(GameText::Get(TEXT("Upgrades.Reason.Requires"), LOCTEXT("ReasonRequires", "Requires {0}")),
				RequiredUpgrade ? RequiredUpgrade->DisplayName : FText::FromName(Required.GetTagName()));
			return false;
		}
	}
	if (!RequiredStations.IsEmpty())
	{
		const AUpgradeWorkbench* Bench = Cast<AUpgradeWorkbench>(Station);
		if (!Bench || !Bench->StationTags.HasAll(RequiredStations))
		{
			Offer.State = EUpgradeOfferState::Locked;
			Offer.Reason = GameText::Get(TEXT("Upgrades.Reason.Station"), LOCTEXT("ReasonStation", "Needs another workbench"));
			return false;
		}
	}
	return true;
}

void UUpgradeSubsystem::FillPrice(const FUpgradePrice& Price, AActor* User, AActor* Station, FUpgradeOffer& Offer) const
{
	bool bMissing = false;
	FText FirstMissing;
	for (const FUpgradeItemAmount& Cost : Price.Materials)
	{
		if (!Cost.Item || Cost.Count <= 0)
		{
			continue;
		}
		FUpgradeMaterialStatus& Status = Offer.Materials.AddDefaulted_GetRef();
		Status.Item = Cost.Item;
		Status.Needed = Cost.Count;
		Status.Owned = CountMaterial(Cost.Item, User, Station);
		if (Status.Owned < Status.Needed && !bMissing)
		{
			bMissing = true;
			FirstMissing = UpgradeSubsystemPrivate::ItemName(Cost.Item);
		}
	}
	Offer.Currency = Price.Currency;
	if (Price.Currency > 0)
	{
		Offer.CurrencyOwned = GetCurrencyBalance(User, ResolveCurrency(Price));
		if (Offer.CurrencyOwned < Price.Currency && !bMissing)
		{
			bMissing = true;
			FirstMissing = GameText::Get(TEXT("Upgrades.Money"), LOCTEXT("Money", "credits"));
		}
	}
	if (bMissing && Offer.State == EUpgradeOfferState::Available)
	{
		Offer.State = EUpgradeOfferState::MissingMaterials;
		Offer.Reason = FText::Format(GameText::Get(TEXT("Upgrades.Reason.Missing"), LOCTEXT("ReasonMissing", "Not enough {0}")), FirstMissing);
	}
}

FUpgradeOffer UUpgradeSubsystem::GetUpgradeOffer(UUpgradeDefinition* Upgrade, AActor* User, AActor* Station) const
{
	FUpgradeOffer Offer;
	Offer.Upgrade = Upgrade;
	if (!Upgrade)
	{
		return Offer;
	}
	Offer.State = EUpgradeOfferState::Available;
	Offer.CurrentRank = GetRank(Upgrade->UpgradeId);
	Offer.MaxRank = Upgrade->GetMaxRank();

	if (!CheckRequirements(Upgrade->Schematic, FGameplayTagContainer(), FGameplayTagContainer(), Station, Offer))
	{
		return Offer;
	}
	if (Offer.CurrentRank >= Offer.MaxRank)
	{
		Offer.State = EUpgradeOfferState::Maxed;
		Offer.Reason = GameText::Get(TEXT("Upgrades.Reason.Maxed"), LOCTEXT("ReasonMaxed", "Fully upgraded"));
		return Offer;
	}

	const FUpgradeRank& Next = Upgrade->Ranks[Offer.CurrentRank];
	Offer.NextDescription = Next.Description;
	Offer.WorkHours = Next.WorkHours;

	if (const FUpgradeJob* Job = Jobs.FindByPredicate([Upgrade](const FUpgradeJob& J) { return J.UpgradeId == Upgrade->UpgradeId; }))
	{
		Offer.State = EUpgradeOfferState::Busy;
		Offer.WorkProgress01 = Job->TotalSeconds > 0.0 ? static_cast<float>(1.0 - Job->RemainingSeconds / Job->TotalSeconds) : 1.f;
		Offer.Reason = GameText::Get(TEXT("Upgrades.Reason.Installing"), LOCTEXT("ReasonInstalling", "Being installed"));
		return Offer;
	}
	if (!CheckRequirements(FGameplayTag(), Upgrade->RequiredUpgrades, Upgrade->RequiredStations, Station, Offer))
	{
		return Offer;
	}
	FillPrice(Next.Price, User, Station, Offer);
	if (Offer.State == EUpgradeOfferState::Available && Next.WorkHours > 0.f && IsWorkshopBusy())
	{
		Offer.State = EUpgradeOfferState::Busy;
		Offer.Reason = GameText::Get(TEXT("Upgrades.Reason.WorkshopBusy"), LOCTEXT("ReasonWorkshopBusy", "The workshop is busy"));
	}
	return Offer;
}

FUpgradeOffer UUpgradeSubsystem::GetRecipeOffer(UCraftRecipe* Recipe, AActor* User, AActor* Station) const
{
	FUpgradeOffer Offer;
	Offer.Recipe = Recipe;
	if (!Recipe)
	{
		return Offer;
	}
	Offer.State = EUpgradeOfferState::Available;
	Offer.NextDescription = Recipe->Description;
	if (!CheckRequirements(Recipe->Schematic, Recipe->RequiredUpgrades, Recipe->RequiredStations, Station, Offer))
	{
		return Offer;
	}
	if (Recipe->Action.IsValid())
	{
		const UUpgradeExtension* Handler = nullptr;
		for (const UUpgradeExtension* Extension : Extensions)
		{
			if (Extension && Extension->HandlesAction(Recipe->Action))
			{
				Handler = Extension;
				break;
			}
		}
		FText Reason;
		if (!Handler)
		{
			Offer.State = EUpgradeOfferState::Locked;
			Offer.Reason = GameText::Get(TEXT("Upgrades.Reason.Unavailable"), LOCTEXT("ReasonUnavailable", "Unavailable"));
			return Offer;
		}
		if (!Handler->CanPerformAction(Recipe->Action, User, Reason))
		{
			Offer.State = EUpgradeOfferState::Locked;
			Offer.Reason = Reason;
			return Offer;
		}
	}
	if (!HasRoomFor(Recipe->Outputs, User, Station))
	{
		Offer.State = EUpgradeOfferState::Locked;
		Offer.Reason = GameText::Get(TEXT("Upgrades.Reason.NoRoom"), LOCTEXT("ReasonNoRoom", "No room for it"));
		return Offer;
	}
	FillPrice(Recipe->Price, User, Station, Offer);
	return Offer;
}

TArray<FUpgradeOffer> UUpgradeSubsystem::GetUpgradeOffers(AActor* User, AActor* Station, bool bIncludeHidden) const
{
	TArray<UUpgradeDefinition*> Sorted = GetUpgrades();
	Sorted.RemoveAll([](const UUpgradeDefinition* U) { return U == nullptr; });
	Sorted.Sort([](const UUpgradeDefinition& A, const UUpgradeDefinition& B)
	{
		const FString GroupA = A.Group.ToString();
		const FString GroupB = B.Group.ToString();
		return GroupA != GroupB ? GroupA < GroupB : A.SortOrder < B.SortOrder;
	});
	TArray<FUpgradeOffer> Result;
	for (UUpgradeDefinition* Upgrade : Sorted)
	{
		FUpgradeOffer Offer = GetUpgradeOffer(Upgrade, User, Station);
		if (Offer.State != EUpgradeOfferState::Hidden || bIncludeHidden)
		{
			Result.Add(MoveTemp(Offer));
		}
	}
	return Result;
}

TArray<FUpgradeOffer> UUpgradeSubsystem::GetRecipeOffers(AActor* User, AActor* Station, bool bIncludeHidden) const
{
	TArray<UCraftRecipe*> Sorted = GetRecipes();
	Sorted.RemoveAll([](const UCraftRecipe* R) { return R == nullptr; });
	Sorted.Sort([](const UCraftRecipe& A, const UCraftRecipe& B)
	{
		const FString GroupA = A.Group.ToString();
		const FString GroupB = B.Group.ToString();
		return GroupA != GroupB ? GroupA < GroupB : A.SortOrder < B.SortOrder;
	});
	TArray<FUpgradeOffer> Result;
	for (UCraftRecipe* Recipe : Sorted)
	{
		FUpgradeOffer Offer = GetRecipeOffer(Recipe, User, Station);
		if (Offer.State != EUpgradeOfferState::Hidden || bIncludeHidden)
		{
			Result.Add(MoveTemp(Offer));
		}
	}
	return Result;
}

TArray<UItemDefinition*> UUpgradeSubsystem::GetSalvageableItems(AActor* User, AActor* Station) const
{
	TArray<UItemDefinition*> Result;
	TArray<UInventoryComponent*> Inventories = UInventoryFunctionLibrary::GetActorInventories(User);
	Inventories.Append(UpgradeSubsystemPrivate::GetStationInventories(Station));
	for (const UInventoryComponent* Inventory : Inventories)
	{
		if (!Inventory)
		{
			continue;
		}
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			if (!Slot.IsEmpty() && Slot.ItemDef && Slot.ItemDef->FindFragment<UUpgradeSalvageFragment>())
			{
				Result.AddUnique(Slot.ItemDef);
			}
		}
	}
	return Result;
}

// ---------------------------------------------------------------------------------------------
// Doing it
// ---------------------------------------------------------------------------------------------

bool UUpgradeSubsystem::BuyUpgrade(UUpgradeDefinition* Upgrade, AActor* User, AActor* Station, FText& OutReason)
{
	const FUpgradeOffer Offer = GetUpgradeOffer(Upgrade, User, Station);
	if (!Upgrade || Offer.State != EUpgradeOfferState::Available)
	{
		OutReason = Offer.Reason;
		return false;
	}
	const int32 NewRank = Offer.CurrentRank + 1;
	const FUpgradeRank& Rank = Upgrade->Ranks[Offer.CurrentRank];
	if (!Pay(Rank.Price, User, Station))
	{
		OutReason = GameText::Get(TEXT("Upgrades.Reason.PaymentFailed"), LOCTEXT("ReasonPaymentFailed", "Could not take the materials"));
		return false;
	}
	Publish(UpgradeTags::Event_Upgrade_Purchased, Station, User, Upgrade->UpgradeId, static_cast<float>(NewRank));

	const UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr;
	const double WorkSeconds = Rank.WorkHours <= 0.f ? 0.0 : (Clock ? Clock->HoursToGameSeconds(Rank.WorkHours) : Rank.WorkHours * 3600.0);
	if (WorkSeconds <= 0.0)
	{
		InstallRank(Upgrade->UpgradeId, NewRank, Station);
		OutReason = FText::Format(GameText::Get(TEXT("Upgrades.Done.Installed"), LOCTEXT("DoneInstalled", "{0} installed")), Upgrade->DisplayName);
		return true;
	}
	FUpgradeJob& Job = Jobs.AddDefaulted_GetRef();
	Job.UpgradeId = Upgrade->UpgradeId;
	Job.Rank = NewRank;
	Job.TotalSeconds = WorkSeconds;
	Job.RemainingSeconds = WorkSeconds;
	LastClockSeconds = GetClockSeconds();
	OutReason = FText::Format(GameText::Get(TEXT("Upgrades.Done.Started"), LOCTEXT("DoneStarted", "Work started on {0}")), Upgrade->DisplayName);
	NotifyChanged();
	return true;
}

bool UUpgradeSubsystem::CraftRecipe(UCraftRecipe* Recipe, AActor* User, AActor* Station, FText& OutReason)
{
	const FUpgradeOffer Offer = GetRecipeOffer(Recipe, User, Station);
	if (!Recipe || Offer.State != EUpgradeOfferState::Available)
	{
		OutReason = Offer.Reason;
		return false;
	}
	if (!Pay(Recipe->Price, User, Station))
	{
		OutReason = GameText::Get(TEXT("Upgrades.Reason.PaymentFailed"), LOCTEXT("ReasonPaymentFailed", "Could not take the materials"));
		return false;
	}
	GiveItems(Recipe->Outputs, User, Station);
	if (Recipe->Action.IsValid())
	{
		for (UUpgradeExtension* Extension : Extensions)
		{
			if (Extension && Extension->HandlesAction(Recipe->Action))
			{
				Extension->PerformAction(Recipe->Action, Recipe->ActionMagnitude, User, Station);
				break;
			}
		}
	}
	FGameplayTagContainer Details;
	Details.AddTag(Recipe->RecipeId);
	if (Recipe->Action.IsValid())
	{
		Details.AddTag(Recipe->Action);
	}
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		Bus->PublishEventWithDetails(UpgradeTags::Event_Upgrade_Crafted, Station, Details, 1.f, NAME_None, User);
	}
	OutReason = FText::Format(GameText::Get(TEXT("Upgrades.Done.Crafted"), LOCTEXT("DoneCrafted", "{0} done")), Recipe->DisplayName);
	NotifyChanged();
	return true;
}

bool UUpgradeSubsystem::SalvageItem(UItemDefinition* Item, AActor* User, AActor* Station, FText& OutReason)
{
	const UUpgradeSalvageFragment* Salvage = Item ? Item->FindFragment<UUpgradeSalvageFragment>() : nullptr;
	if (!Salvage)
	{
		OutReason = GameText::Get(TEXT("Upgrades.Reason.CannotSalvage"), LOCTEXT("ReasonCannotSalvage", "Cannot be taken apart"));
		return false;
	}
	TArray<UInventoryComponent*> Sources = UInventoryFunctionLibrary::GetActorInventories(User);
	Sources.Append(UpgradeSubsystemPrivate::GetStationInventories(Station));
	UInventoryComponent* Source = nullptr;
	for (UInventoryComponent* Inventory : Sources)
	{
		if (Inventory && Inventory->HasItem(Item, 1))
		{
			Source = Inventory;
			break;
		}
	}
	if (!Source)
	{
		OutReason = FText::Format(GameText::Get(TEXT("Upgrades.Reason.Missing"), LOCTEXT("ReasonMissing", "Not enough {0}")), Item->DisplayName);
		return false;
	}
	// The salvaged item frees its slot first, so a full bag can still take what comes out of it.
	Source->RemoveItem(Item, 1);
	if (!HasRoomFor(Salvage->Yield, User, Station))
	{
		Source->AddItem(Item, 1);
		OutReason = GameText::Get(TEXT("Upgrades.Reason.NoRoom"), LOCTEXT("ReasonNoRoom", "No room for it"));
		return false;
	}
	GiveItems(Salvage->Yield, User, Station);
	Publish(UpgradeTags::Event_Upgrade_Salvaged, Station, User, FGameplayTag(), 1.f, Item);
	OutReason = FText::Format(GameText::Get(TEXT("Upgrades.Done.Salvaged"), LOCTEXT("DoneSalvaged", "{0} taken apart")), Item->DisplayName);
	NotifyChanged();
	return true;
}

int32 UUpgradeSubsystem::CountMaterial(const UItemDefinition* Item, AActor* User, AActor* Station) const
{
	if (!Item)
	{
		return 0;
	}
	int32 Total = UInventoryFunctionLibrary::GetActorItemCount(User, Item);
	if (Station && Station != User)
	{
		Total += UpgradeSubsystemPrivate::CountInInventories(UpgradeSubsystemPrivate::GetStationInventories(Station), Item);
	}
	for (const UUpgradeExtension* Extension : Extensions)
	{
		Total += Extension ? FMath::Max(0, Extension->CountStockMaterial(Item, User, Station)) : 0;
	}
	return Total;
}

bool UUpgradeSubsystem::HasRoomFor(const TArray<FUpgradeItemAmount>& Items, AActor* User, AActor* Station) const
{
	for (const FUpgradeItemAmount& Entry : Items)
	{
		if (!Entry.Item || Entry.Count <= 0)
		{
			continue;
		}
		int32 Room = UInventoryFunctionLibrary::GetActorRoomForItem(User, Entry.Item);
		if (Station && Station != User)
		{
			Room += UpgradeSubsystemPrivate::RoomInInventories(UpgradeSubsystemPrivate::GetStationInventories(Station), Entry.Item);
		}
		if (Room < Entry.Count)
		{
			return false;
		}
	}
	return true;
}

bool UUpgradeSubsystem::Pay(const FUpgradePrice& Price, AActor* User, AActor* Station)
{
	// Checked again here: the screen may be stale.
	for (const FUpgradeItemAmount& Cost : Price.Materials)
	{
		if (Cost.Item && Cost.Count > 0 && CountMaterial(Cost.Item, User, Station) < Cost.Count)
		{
			return false;
		}
	}
	const FGameplayTag Currency = ResolveCurrency(Price);
	UUpgradeExtension* MoneyHandler = nullptr;
	if (Price.Currency > 0)
	{
		for (UUpgradeExtension* Extension : Extensions)
		{
			int32 Balance = 0;
			if (Extension && Extension->GetCurrencyBalance(User, Currency, Balance))
			{
				if (Balance >= Price.Currency)
				{
					MoneyHandler = Extension;
				}
				break;
			}
		}
		if (!MoneyHandler || !MoneyHandler->SpendCurrency(User, Currency, Price.Currency))
		{
			return false;
		}
	}
	for (const FUpgradeItemAmount& Cost : Price.Materials)
	{
		if (Cost.Item && Cost.Count > 0)
		{
			const int32 Taken = TakeMaterial(Cost.Item, Cost.Count, User, Station);
			if (Taken < Cost.Count)
			{
				UE_LOG(LogUpgrades, Warning, TEXT("Only %d/%d %s could be taken."), Taken, Cost.Count, *Cost.Item->GetName());
			}
		}
	}
	return true;
}

int32 UUpgradeSubsystem::TakeMaterial(UItemDefinition* Item, int32 Count, AActor* User, AActor* Station)
{
	int32 Remaining = Count;
	TArray<UInventoryComponent*> Inventories = UInventoryFunctionLibrary::GetActorInventories(User);
	if (Station && Station != User)
	{
		Inventories.Append(UpgradeSubsystemPrivate::GetStationInventories(Station));
	}
	for (UInventoryComponent* Inventory : Inventories)
	{
		if (Inventory && Remaining > 0)
		{
			Remaining -= Inventory->RemoveItem(Item, Remaining);
		}
	}
	for (UUpgradeExtension* Extension : Extensions)
	{
		if (Extension && Remaining > 0)
		{
			Remaining -= FMath::Max(0, Extension->TakeStockMaterial(Item, Remaining, User, Station));
		}
	}
	return Count - Remaining;
}

void UUpgradeSubsystem::GiveItems(const TArray<FUpgradeItemAmount>& Items, AActor* User, AActor* Station)
{
	for (const FUpgradeItemAmount& Entry : Items)
	{
		if (!Entry.Item || Entry.Count <= 0)
		{
			continue;
		}
		int32 Remaining = Entry.Count - UInventoryFunctionLibrary::AddItemToActor(User, Entry.Item, Entry.Count);
		if (Remaining > 0 && Station && Station != User)
		{
			Remaining -= UInventoryFunctionLibrary::AddItemToActor(Station, Entry.Item, Remaining);
		}
		if (Remaining > 0)
		{
			UE_LOG(LogUpgrades, Warning, TEXT("%d %s lost: no room left."), Remaining, *Entry.Item->GetName());
		}
	}
}

FGameplayTag UUpgradeSubsystem::ResolveCurrency(const FUpgradePrice& Price) const
{
	return Price.CurrencyTag.IsValid() ? Price.CurrencyTag : GetDefault<UUpgradeSettings>()->DefaultCurrency;
}

int32 UUpgradeSubsystem::GetCurrencyBalance(const AActor* User, FGameplayTag Currency) const
{
	for (const UUpgradeExtension* Extension : Extensions)
	{
		int32 Balance = 0;
		if (Extension && Extension->GetCurrencyBalance(User, Currency, Balance))
		{
			return Balance;
		}
	}
	return 0;
}

bool UUpgradeSubsystem::IsWorkshopBusy() const
{
	const int32 MaxJobs = GetDefault<UUpgradeSettings>()->MaxParallelJobs;
	return MaxJobs > 0 && Jobs.Num() >= MaxJobs;
}

void UUpgradeSubsystem::InstallRank(FGameplayTag UpgradeId, int32 Rank, AActor* Station)
{
	int32& Current = Ranks.FindOrAdd(UpgradeId);
	Current = FMath::Max(Current, Rank);
	UE_LOG(LogUpgrades, Log, TEXT("%s rank %d installed."), *UpgradeId.ToString(), Rank);
	OnUpgradeInstalled.Broadcast(UpgradeId, Rank);
	Publish(UpgradeTags::Event_Upgrade_Completed, Station, nullptr, UpgradeId, static_cast<float>(Rank));
	ReapplyAll();
	NotifyChanged();
}

// ---------------------------------------------------------------------------------------------
// Receivers
// ---------------------------------------------------------------------------------------------

void UUpgradeSubsystem::RegisterReceiver(AActor* Actor)
{
	if (!Actor)
	{
		return;
	}
	Receivers.RemoveAll([](const TWeakObjectPtr<AActor>& Weak) { return !Weak.IsValid(); });
	Receivers.AddUnique(Actor);
	ApplyTo(Actor);
}

void UUpgradeSubsystem::UnregisterReceiver(AActor* Actor)
{
	Receivers.Remove(Actor);
	for (UUpgradeExtension* Extension : Extensions)
	{
		if (Extension)
		{
			Extension->ForgetActor(Actor);
		}
	}
}

void UUpgradeSubsystem::ReapplyAll()
{
	Receivers.RemoveAll([](const TWeakObjectPtr<AActor>& Weak) { return !Weak.IsValid(); });
	const TArray<TWeakObjectPtr<AActor>> Copy = Receivers;
	for (const TWeakObjectPtr<AActor>& Weak : Copy)
	{
		ApplyTo(Weak.Get());
	}
}

void UUpgradeSubsystem::ApplyTo(AActor* Actor)
{
	if (!Actor)
	{
		return;
	}
	for (UUpgradeExtension* Extension : Extensions)
	{
		if (Extension)
		{
			Extension->ApplyUpgrades(Actor);
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Debug
// ---------------------------------------------------------------------------------------------

void UUpgradeSubsystem::SetRank(FGameplayTag UpgradeId, int32 Rank)
{
	if (!UpgradeId.IsValid())
	{
		return;
	}
	Jobs.RemoveAll([&UpgradeId](const FUpgradeJob& Job) { return Job.UpgradeId == UpgradeId; });
	if (Rank <= 0)
	{
		Ranks.Remove(UpgradeId);
		ReapplyAll();
		NotifyChanged();
		return;
	}
	Ranks.Add(UpgradeId, Rank);
	OnUpgradeInstalled.Broadcast(UpgradeId, Rank);
	ReapplyAll();
	NotifyChanged();
}

void UUpgradeSubsystem::FinishAllJobs()
{
	const TArray<FUpgradeJob> Finished = Jobs;
	Jobs.Reset();
	for (const FUpgradeJob& Job : Finished)
	{
		InstallRank(Job.UpgradeId, Job.Rank, nullptr);
	}
	NotifyChanged();
}

void UUpgradeSubsystem::ResetAll()
{
	Ranks.Reset();
	Jobs.Reset();
	Schematics.Reset();
	ReapplyAll();
	NotifyChanged();
}

// ---------------------------------------------------------------------------------------------
// Save
// ---------------------------------------------------------------------------------------------

FInstancedStruct UUpgradeSubsystem::CaptureState_Implementation() const
{
	FUpgradeSaveData Data;
	Data.Ranks = Ranks;
	Data.Schematics = Schematics;
	Data.Jobs = Jobs;
	return FInstancedStruct::Make(Data);
}

void UUpgradeSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FUpgradeSaveData* Data = InState.GetPtr<FUpgradeSaveData>())
	{
		Ranks = Data->Ranks;
		Schematics = Data->Schematics;
		Jobs = Data->Jobs;
		LastClockSeconds = -1.0;
		ReapplyAll();
		NotifyChanged();
	}
}

// ---------------------------------------------------------------------------------------------
// Jobs
// ---------------------------------------------------------------------------------------------

double UUpgradeSubsystem::GetClockSeconds() const
{
	const UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr;
	return Clock ? Clock->GetGameTimeSeconds() : -1.0;
}

TStatId UUpgradeSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UUpgradeSubsystem, STATGROUP_Tickables);
}

ETickableTickType UUpgradeSubsystem::GetTickableTickType() const
{
	return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional;
}

bool UUpgradeSubsystem::IsTickable() const
{
	if (Jobs.IsEmpty())
	{
		return false;
	}
	const UWorld* World = GetTickableGameObjectWorld();
	return World && World->IsGameWorld() && !World->IsPaused();
}

UWorld* UUpgradeSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetWorld() : nullptr;
}

void UUpgradeSubsystem::Tick(float DeltaTime)
{
	double Elapsed = DeltaTime;
	const double Now = GetClockSeconds();
	if (Now >= 0.0)
	{
		// The game clock decides (it stops, speeds up, jumps). A clock going back (load) counts as 0.
		Elapsed = LastClockSeconds >= 0.0 ? FMath::Max(0.0, Now - LastClockSeconds) : 0.0;
		LastClockSeconds = Now;
	}
	if (Elapsed <= 0.0)
	{
		return;
	}
	TArray<FUpgradeJob> Finished;
	for (int32 Index = Jobs.Num() - 1; Index >= 0; --Index)
	{
		Jobs[Index].RemainingSeconds -= Elapsed;
		if (Jobs[Index].RemainingSeconds <= 0.0)
		{
			Finished.Add(Jobs[Index]);
			Jobs.RemoveAt(Index);
		}
	}
	for (const FUpgradeJob& Job : Finished)
	{
		InstallRank(Job.UpgradeId, Job.Rank, nullptr);
	}
}

// ---------------------------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------------------------

void UUpgradeSubsystem::Publish(FGameplayTag EventTag, AActor* Sender, AActor* Instigator, FGameplayTag Detail, float Magnitude, UObject* Payload) const
{
	UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, Sender, Instigator);
	if (Detail.IsValid())
	{
		Context.AdditionalTags.AddTag(Detail);
	}
	Context.Magnitude = Magnitude;
	Context.Payload = Payload;
	if (const UWorld* World = GetTickableGameObjectWorld())
	{
		Context.WorldTimeSeconds = World->GetTimeSeconds();
	}
	Bus->Broadcast(EventTag, Context);
}

void UUpgradeSubsystem::NotifyChanged()
{
	OnUpgradesChanged.Broadcast();
}

#undef LOCTEXT_NAMESPACE
