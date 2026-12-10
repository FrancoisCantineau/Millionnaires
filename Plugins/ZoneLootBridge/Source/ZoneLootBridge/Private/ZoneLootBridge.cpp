#include "ZoneLootBridge.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/GameInstance.h"
#include "ItemDefinition.h"
#include "LootSubsystem.h"
#include "ZoneDefinition.h"
#include "ZoneResourceSubsystem.h"

namespace ZoneLootBridge
{
	static constexpr float Epsilon = 0.001f;
}

void UZoneLootProviderSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	ULootSubsystem* Loot = Collection.InitializeDependency<ULootSubsystem>();
	Collection.InitializeDependency<UZoneResourceSubsystem>();
	Super::Initialize(Collection);

	BuildCatalog();
	if (Loot)
	{
		Loot->RegisterZoneProvider(this, GetDefault<UZoneLootSettings>()->ProviderPriority);
	}
	UE_LOG(LogZoneLootBridge, Log, TEXT("Loot now draws from zone stocks (%d item(s) with a Zone Loot fragment)."), Catalog.Num());
}

void UZoneLootProviderSubsystem::Deinitialize()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (ULootSubsystem* Loot = GI->GetSubsystem<ULootSubsystem>())
		{
			Loot->UnregisterZoneProvider(this);
		}
	}
	Catalog.Reset();
	Super::Deinitialize();
}

UZoneResourceSubsystem* UZoneLootProviderSubsystem::GetZones() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UZoneResourceSubsystem>() : nullptr;
}

void UZoneLootProviderSubsystem::AddCatalogItem(UItemDefinition* Item)
{
	if (Item && Item->FindFragment<UZoneLootFragment>())
	{
		Catalog.AddUnique(Item);
	}
}

TArray<UItemDefinition*> UZoneLootProviderSubsystem::GetCatalog() const
{
	TArray<UItemDefinition*> Result;
	for (const TObjectPtr<UItemDefinition>& Item : Catalog)
	{
		Result.Add(Item.Get());
	}
	return Result;
}

void UZoneLootProviderSubsystem::BuildCatalog()
{
	Catalog.Reset();
	const UZoneLootSettings* Settings = GetDefault<UZoneLootSettings>();

	for (const TSoftObjectPtr<UItemDefinition>& Soft : Settings->Items)
	{
		AddCatalogItem(Soft.LoadSynchronous());
	}

	if (!Settings->bAutoDiscoverItems)
	{
		return;
	}
	IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	TArray<FAssetData> Assets;
	AssetRegistry.GetAssetsByClass(UItemDefinition::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
	for (const FAssetData& Asset : Assets)
	{
		if (Settings->DiscoveryPaths.Num() > 0)
		{
			const FString PackagePath = Asset.PackagePath.ToString();
			const bool bInPaths = Settings->DiscoveryPaths.ContainsByPredicate([&PackagePath](const FDirectoryPath& Dir)
			{
				return !Dir.Path.IsEmpty() && PackagePath.StartsWith(Dir.Path);
			});
			if (!bInPaths)
			{
				continue;
			}
		}
		AddCatalogItem(Cast<UItemDefinition>(Asset.GetAsset()));
	}
}

FGameplayTag UZoneLootProviderSubsystem::ZoneOf(const FLootQuery& Query) const
{
	if (Query.Zone.IsValid())
	{
		return Query.Zone;
	}
	const UZoneResourceSubsystem* Zones = GetZones();
	return Zones ? Zones->FindZoneAtLocation(Query.Location) : FGameplayTag();
}

FGameplayTag UZoneLootProviderSubsystem::ResolveZone_Implementation(const FLootQuery& Query)
{
	const UZoneResourceSubsystem* Zones = GetZones();
	return Zones ? Zones->FindZoneAtLocation(Query.Location) : FGameplayTag();
}

bool UZoneLootProviderSubsystem::GetLootCandidates_Implementation(const FLootQuery& Query, TArray<FLootCandidate>& OutCandidates)
{
	OutCandidates.Reset();
	const UZoneResourceSubsystem* Zones = GetZones();
	const FGameplayTag Zone = ZoneOf(Query);
	if (!Zones || !Zone.IsValid())
	{
		// Unknown place: the container keeps its own table.
		return false;
	}
	const UZoneLootSettings* Settings = GetDefault<UZoneLootSettings>();
	const UZoneDefinition* ZoneDef = Zones->GetZoneDefinition(Zone);
	const FGameplayTagContainer ZoneTraits = ZoneDef ? ZoneDef->ZoneTraits : FGameplayTagContainer();

	// True once the zone is known to deal in something this container could hold, even if it is
	// empty now: an emptied kitchen gives empty fridges instead of falling back to a table.
	bool bZoneRelevant = false;

	for (const TObjectPtr<UItemDefinition>& ItemPtr : Catalog)
	{
		UItemDefinition* Item = ItemPtr.Get();
		const UZoneLootFragment* Loot = Item ? Item->FindFragment<UZoneLootFragment>() : nullptr;
		if (!Loot || !Loot->Resource.IsValid() || Loot->Weight <= 0.f)
		{
			continue;
		}
		if (Loot->ContainerTags.Num() > 0 && !Query.ContainerTags.HasAny(Loot->ContainerTags))
		{
			continue;
		}
		if (Loot->RequiredZoneTraits.Num() > 0 && !ZoneTraits.HasAll(Loot->RequiredZoneTraits))
		{
			continue;
		}
		const float MaxStock = Zones->GetMaxStock(Zone, Loot->Resource);
		const float Stock = Zones->GetStock(Zone, Loot->Resource);
		if (MaxStock <= 0.f && Stock <= 0.f)
		{
			continue;
		}
		bZoneRelevant = true;

		const float UnitsPerItem = FMath::Max(ZoneLootBridge::Epsilon, Loot->UnitsPerItem);
		const int32 Affordable = FMath::FloorToInt((Stock + ZoneLootBridge::Epsilon) / UnitsPerItem);
		if (Affordable <= 0)
		{
			continue;
		}

		float Weight = Loot->Weight;
		if (Settings->bScaleWeightWithStock)
		{
			Weight *= FMath::Lerp(Settings->MinWeightScale, 1.f, Zones->GetFullness(Zone, Loot->Resource));
		}

		FLootCandidate& Candidate = OutCandidates.AddDefaulted_GetRef();
		Candidate.Item = Item;
		Candidate.Weight = Weight;
		Candidate.MinQuantity = FMath::Clamp(Loot->MinQuantity, 1, Affordable);
		Candidate.MaxQuantity = FMath::Clamp(Loot->MaxQuantity, Candidate.MinQuantity, Affordable);
	}
	return bZoneRelevant;
}

int32 UZoneLootProviderSubsystem::ReserveLoot_Implementation(const FLootQuery& Query, UItemDefinition* Item, int32 Quantity)
{
	if (!Item || Quantity <= 0)
	{
		return 0;
	}
	const UZoneLootFragment* Loot = Item->FindFragment<UZoneLootFragment>();
	UZoneResourceSubsystem* Zones = GetZones();
	const FGameplayTag Zone = ZoneOf(Query);
	if (!Loot || !Loot->Resource.IsValid() || !Zones || !Zone.IsValid())
	{
		// Not a zone item (came from the container's own table): nothing to take.
		return Quantity;
	}

	const float UnitsPerItem = FMath::Max(ZoneLootBridge::Epsilon, Loot->UnitsPerItem);
	const float Taken = Zones->TakeResource(Zone, Loot->Resource, Quantity * UnitsPerItem);
	const int32 Granted = FMath::Clamp(FMath::FloorToInt((Taken + ZoneLootBridge::Epsilon) / UnitsPerItem), 0, Quantity);
	const float Leftover = Taken - Granted * UnitsPerItem;
	if (Leftover > ZoneLootBridge::Epsilon)
	{
		// Not enough for one more item: the crumbs go back to the zone.
		Zones->AddResource(Zone, Loot->Resource, Leftover);
	}
	return Granted;
}
