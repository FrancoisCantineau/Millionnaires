#include "ZoneResourceSubsystem.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Modules/ModuleManager.h"
#include "StructUtils/InstancedStruct.h"
#include "ZoneDefinition.h"
#include "ZoneResourceSettings.h"
#include "ZoneResourcesLog.h"
#include "ZoneVolume.h"

namespace ZoneResources
{
	static constexpr float Epsilon = KINDA_SMALL_NUMBER;
}

// ---------------------------------------------------------------------------------------------
// Lifecycle

void UZoneResourceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);

	DiscoverZoneAssets();

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("ZoneResources"), this);
	}
}

UZoneResourceSubsystem* UZoneResourceSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UZoneResourceSubsystem>() : nullptr;
}

void UZoneResourceSubsystem::DiscoverZoneAssets()
{
	const UZoneResourceSettings* Settings = GetDefault<UZoneResourceSettings>();

	for (const TSoftObjectPtr<UZoneDefinition>& Soft : Settings->ZoneDefinitions)
	{
		if (UZoneDefinition* Def = Soft.LoadSynchronous())
		{
			RegisterZone(Def);
		}
	}

	if (!Settings->bAutoDiscoverZoneAssets)
	{
		return;
	}

	IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();

	TArray<FAssetData> Assets;
	AssetRegistry.GetAssetsByClass(UZoneDefinition::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);

	for (const FAssetData& Asset : Assets)
	{
		if (Settings->DiscoveryPaths.Num() > 0)
		{
			const FString PackagePath = Asset.PackagePath.ToString();
			bool bInPaths = false;
			for (const FDirectoryPath& Dir : Settings->DiscoveryPaths)
			{
				if (!Dir.Path.IsEmpty() && PackagePath.StartsWith(Dir.Path))
				{
					bInPaths = true;
					break;
				}
			}
			if (!bInPaths)
			{
				continue;
			}
		}

		if (UZoneDefinition* Def = Cast<UZoneDefinition>(Asset.GetAsset()))
		{
			RegisterZone(Def);
		}
	}

	UE_LOG(LogZoneResources, Log, TEXT("%d zone(s) registered."), Zones.Num());
}

// ---------------------------------------------------------------------------------------------
// Zones

void UZoneResourceSubsystem::RegisterZone(UZoneDefinition* Definition)
{
	if (!Definition || !Definition->ZoneTag.IsValid())
	{
		UE_LOG(LogZoneResources, Warning, TEXT("RegisterZone: %s has no Zone Tag, ignored."), *GetNameSafe(Definition));
		return;
	}

	if (const TObjectPtr<UZoneDefinition>* Existing = Zones.Find(Definition->ZoneTag))
	{
		if (*Existing == Definition)
		{
			return;
		}
		UE_LOG(LogZoneResources, Warning, TEXT("Zone %s defined twice (%s and %s): the last one wins."),
			*Definition->ZoneTag.ToString(), *GetNameSafe(Existing->Get()), *GetNameSafe(Definition));
	}

	Zones.Add(Definition->ZoneTag, Definition);
	InitStocksFor(Definition, /*bOverwrite*/ false);

	if (Definition->bKnownAtStart)
	{
		KnownZones.AddTag(Definition->ZoneTag);
	}
}

void UZoneResourceSubsystem::InitStocksFor(const UZoneDefinition* Definition, bool bOverwrite)
{
	TArray<FZoneResourceStockState>& Lines = Stocks.FindOrAdd(Definition->ZoneTag);

	for (const FZoneResourceStock& Stock : Definition->Resources)
	{
		if (!Stock.Resource.IsValid())
		{
			continue;
		}

		FZoneResourceStockState* Line = Lines.FindByPredicate([&](const FZoneResourceStockState& L) { return L.Resource == Stock.Resource; });
		if (Line && !bOverwrite)
		{
			continue;
		}
		if (!Line)
		{
			Line = &Lines.AddDefaulted_GetRef();
			Line->Zone = Definition->ZoneTag;
			Line->Resource = Stock.Resource;
		}
		Line->Amount = FMath::Max(0.f, Stock.InitialAmount);
		Line->MaxAmount = Stock.GetEffectiveMax();
		Line->RegenPerDay = FMath::Max(0.f, Stock.RegenPerDay);
	}
}

UZoneDefinition* UZoneResourceSubsystem::GetZoneDefinition(FGameplayTag Zone, bool bExactOnly) const
{
	FGameplayTag Current = Zone;
	while (Current.IsValid())
	{
		if (const TObjectPtr<UZoneDefinition>* Found = Zones.Find(Current))
		{
			return Found->Get();
		}
		if (bExactOnly)
		{
			return nullptr;
		}
		Current = Current.RequestDirectParent();
	}
	return nullptr;
}

TArray<UZoneDefinition*> UZoneResourceSubsystem::GetAllZones() const
{
	TArray<UZoneDefinition*> Result;
	Result.Reserve(Zones.Num());
	for (const TPair<FGameplayTag, TObjectPtr<UZoneDefinition>>& Pair : Zones)
	{
		Result.Add(Pair.Value.Get());
	}
	return Result;
}

TArray<UZoneDefinition*> UZoneResourceSubsystem::GetChildZones(FGameplayTag Zone) const
{
	TArray<UZoneDefinition*> Result;
	for (const TPair<FGameplayTag, TObjectPtr<UZoneDefinition>>& Pair : Zones)
	{
		if (Pair.Key != Zone && IsZoneUnder(Pair.Key, Zone))
		{
			Result.Add(Pair.Value.Get());
		}
	}
	return Result;
}

bool UZoneResourceSubsystem::IsZoneUnder(const FGameplayTag& Candidate, const FGameplayTag& Root)
{
	// An empty root means "everywhere".
	return !Root.IsValid() || Candidate.MatchesTag(Root);
}

float UZoneResourceSubsystem::GetTravelCost(FGameplayTag Zone) const
{
	const UZoneDefinition* Def = GetZoneDefinition(Zone);
	return Def ? Def->TravelCost : -1.f;
}

float UZoneResourceSubsystem::GetDanger(FGameplayTag Zone) const
{
	const UZoneDefinition* Def = GetZoneDefinition(Zone);
	float Danger = Def ? Def->Danger01 : 0.f;

	for (const FZoneDangerModifier& Mod : DangerModifiers)
	{
		// A modifier on Zone.Quarter applies inside Zone.Quarter.Deck1.
		if (Zone.MatchesTag(Mod.Zone))
		{
			Danger += Mod.Value;
		}
	}
	return FMath::Clamp(Danger, 0.f, 1.f);
}

float UZoneResourceSubsystem::GetDangerModifier(FGameplayTag Zone, FName Source) const
{
	const FZoneDangerModifier* Found = DangerModifiers.FindByPredicate([&](const FZoneDangerModifier& M) { return M.Zone == Zone && M.Source == Source; });
	return Found ? Found->Value : 0.f;
}

void UZoneResourceSubsystem::AddDangerModifier(FGameplayTag Zone, FName Source, float Delta, float MinValue, float MaxValue)
{
	const float Lo = FMath::Min(MinValue, MaxValue);
	const float Hi = FMath::Max(MinValue, MaxValue);
	SetDangerModifier(Zone, Source, FMath::Clamp(GetDangerModifier(Zone, Source) + Delta, Lo, Hi));
	if (FZoneDangerModifier* Mod = DangerModifiers.FindByPredicate([&](const FZoneDangerModifier& M) { return M.Zone == Zone && M.Source == Source; }))
	{
		Mod->bFades = true;
	}
}

void UZoneResourceSubsystem::SetDangerModifier(FGameplayTag Zone, FName Source, float Value)
{
	if (!Zone.IsValid())
	{
		return;
	}

	const int32 Index = DangerModifiers.IndexOfByPredicate([&](const FZoneDangerModifier& M) { return M.Zone == Zone && M.Source == Source; });
	if (FMath::IsNearlyZero(Value))
	{
		if (Index == INDEX_NONE)
		{
			return;
		}
		DangerModifiers.RemoveAt(Index);
	}
	else if (Index != INDEX_NONE)
	{
		if (FMath::IsNearlyEqual(DangerModifiers[Index].Value, Value))
		{
			return;
		}
		DangerModifiers[Index].Value = Value;
	}
	else
	{
		FZoneDangerModifier& Mod = DangerModifiers.AddDefaulted_GetRef();
		Mod.Zone = Zone;
		Mod.Source = Source;
		Mod.Value = Value;
	}

	OnDangerChanged.Broadcast(Zone, GetDanger(Zone));
}

void UZoneResourceSubsystem::ClearDangerModifiersFromSource(FName Source)
{
	TArray<FGameplayTag> Touched;
	DangerModifiers.RemoveAll([&](const FZoneDangerModifier& M)
	{
		if (M.Source == Source)
		{
			Touched.AddUnique(M.Zone);
			return true;
		}
		return false;
	});
	for (const FGameplayTag& Zone : Touched)
	{
		OnDangerChanged.Broadcast(Zone, GetDanger(Zone));
	}
}

void UZoneResourceSubsystem::MarkZoneKnown(FGameplayTag Zone)
{
	if (!Zone.IsValid() || KnownZones.HasTagExact(Zone))
	{
		return;
	}
	KnownZones.AddTag(Zone);
	OnZoneDiscovered.Broadcast(Zone);
}

bool UZoneResourceSubsystem::IsZoneKnown(FGameplayTag Zone) const
{
	// HasTag: Zone.Quarter.Deck1 is known when Zone.Quarter is.
	return Zone.IsValid() && Zone.MatchesAny(KnownZones);
}

// ---------------------------------------------------------------------------------------------
// Stocks

TArray<FGameplayTag> UZoneResourceSubsystem::GetZoneAndChildrenOrdered(FGameplayTag Zone, bool bIncludeChildZones) const
{
	TArray<FGameplayTag> Result;
	if (Stocks.Contains(Zone))
	{
		Result.Add(Zone);
	}
	if (!bIncludeChildZones)
	{
		return Result;
	}

	TArray<FGameplayTag> Children;
	for (const TPair<FGameplayTag, TArray<FZoneResourceStockState>>& Pair : Stocks)
	{
		if (Pair.Key != Zone && IsZoneUnder(Pair.Key, Zone))
		{
			Children.Add(Pair.Key);
		}
	}
	// Nearest first, then by name so the order never depends on map iteration.
	Children.Sort([this](const FGameplayTag& A, const FGameplayTag& B)
	{
		const float CostA = GetTravelCost(A);
		const float CostB = GetTravelCost(B);
		if (!FMath::IsNearlyEqual(CostA, CostB))
		{
			return CostA < CostB;
		}
		return A.GetTagName().LexicalLess(B.GetTagName());
	});
	Result.Append(Children);
	return Result;
}

float UZoneResourceSubsystem::GetStock(FGameplayTag Zone, FGameplayTag Resource, bool bIncludeChildZones) const
{
	float Total = 0.f;
	for (const FGameplayTag& Z : GetZoneAndChildrenOrdered(Zone, bIncludeChildZones))
	{
		for (const FZoneResourceStockState& Line : Stocks.FindChecked(Z))
		{
			if (Line.Resource.MatchesTag(Resource))
			{
				Total += Line.Amount;
			}
		}
	}
	return Total;
}

float UZoneResourceSubsystem::GetMaxStock(FGameplayTag Zone, FGameplayTag Resource, bool bIncludeChildZones) const
{
	float Total = 0.f;
	for (const FGameplayTag& Z : GetZoneAndChildrenOrdered(Zone, bIncludeChildZones))
	{
		for (const FZoneResourceStockState& Line : Stocks.FindChecked(Z))
		{
			if (Line.Resource.MatchesTag(Resource))
			{
				Total += Line.MaxAmount;
			}
		}
	}
	return Total;
}

float UZoneResourceSubsystem::GetFullness(FGameplayTag Zone, FGameplayTag Resource, bool bIncludeChildZones) const
{
	const float Amount = GetStock(Zone, Resource, bIncludeChildZones);
	const float Max = GetMaxStock(Zone, Resource, bIncludeChildZones);
	if (Max <= ZoneResources::Epsilon)
	{
		return Amount > ZoneResources::Epsilon ? 1.f : 0.f;
	}
	return FMath::Clamp(Amount / Max, 0.f, 1.f);
}

TArray<FZoneResourceStockState> UZoneResourceSubsystem::GetStocksInZone(FGameplayTag Zone, bool bIncludeChildZones) const
{
	TArray<FZoneResourceStockState> Result;
	for (const FGameplayTag& Z : GetZoneAndChildrenOrdered(Zone, bIncludeChildZones))
	{
		Result.Append(Stocks.FindChecked(Z));
	}
	return Result;
}

FZoneResourceStockState* UZoneResourceSubsystem::FindLine(FGameplayTag Zone, FGameplayTag Resource)
{
	TArray<FZoneResourceStockState>* Lines = Stocks.Find(Zone);
	return Lines ? Lines->FindByPredicate([&](const FZoneResourceStockState& L) { return L.Resource == Resource; }) : nullptr;
}

void UZoneResourceSubsystem::ChangeLine(FZoneResourceStockState& Line, float Delta)
{
	if (FMath::IsNearlyZero(Delta))
	{
		return;
	}
	const bool bWasEmpty = Line.Amount <= ZoneResources::Epsilon;
	Line.Amount = FMath::Max(0.f, Line.Amount + Delta);
	if (Line.Amount <= ZoneResources::Epsilon)
	{
		Line.Amount = 0.f;
	}

	if (GetDefault<UZoneResourceSettings>()->bLogStockChanges)
	{
		UE_LOG(LogZoneResources, Log, TEXT("%s / %s: %+.2f -> %.2f"), *Line.Zone.ToString(), *Line.Resource.ToString(), Delta, Line.Amount);
	}

	// Copy: listeners may add lines and reallocate the array.
	const FGameplayTag Zone = Line.Zone;
	const FGameplayTag Resource = Line.Resource;
	const float NewAmount = Line.Amount;
	OnStockChanged.Broadcast(Zone, Resource, NewAmount, Delta);
	if (!bWasEmpty && NewAmount <= 0.f)
	{
		OnResourceDepleted.Broadcast(Zone, Resource);
	}
}

float UZoneResourceSubsystem::TakeResource(FGameplayTag Zone, FGameplayTag Resource, float Amount, bool bIncludeChildZones)
{
	if (Amount <= 0.f || !Resource.IsValid())
	{
		return 0.f;
	}

	float Remaining = Amount;
	for (const FGameplayTag& Z : GetZoneAndChildrenOrdered(Zone, bIncludeChildZones))
	{
		// Gather the matching lines first: ChangeLine broadcasts and listeners could touch the array.
		TArray<FGameplayTag> Matching;
		for (const FZoneResourceStockState& Line : Stocks.FindChecked(Z))
		{
			if (Line.Resource.MatchesTag(Resource) && Line.Amount > ZoneResources::Epsilon)
			{
				Matching.Add(Line.Resource);
			}
		}
		for (const FGameplayTag& R : Matching)
		{
			FZoneResourceStockState* Line = FindLine(Z, R);
			if (!Line)
			{
				continue;
			}
			const float Taken = FMath::Min(Line->Amount, Remaining);
			ChangeLine(*Line, -Taken);
			Remaining -= Taken;
			if (Remaining <= ZoneResources::Epsilon)
			{
				return Amount;
			}
		}
	}
	return Amount - Remaining;
}

float UZoneResourceSubsystem::AddResource(FGameplayTag Zone, FGameplayTag Resource, float Amount, bool bClampToMax)
{
	if (Amount <= 0.f || !Zone.IsValid() || !Resource.IsValid())
	{
		return 0.f;
	}

	FZoneResourceStockState* Line = FindLine(Zone, Resource);
	if (!Line)
	{
		Line = &Stocks.FindOrAdd(Zone).AddDefaulted_GetRef();
		Line->Zone = Zone;
		Line->Resource = Resource;
		Line->MaxAmount = 0.f;
	}

	float Added = Amount;
	if (bClampToMax && Line->MaxAmount > 0.f)
	{
		Added = FMath::Clamp(Line->MaxAmount - Line->Amount, 0.f, Amount);
	}
	ChangeLine(*Line, Added);
	return Added;
}

TArray<FZoneResourceQueryResult> UZoneResourceSubsystem::FindZonesWithResource(const FZoneResourceQuery& Query) const
{
	TArray<FZoneResourceQueryResult> Results;
	if (!Query.Resource.IsValid())
	{
		return Results;
	}

	for (const TPair<FGameplayTag, TArray<FZoneResourceStockState>>& Pair : Stocks)
	{
		const FGameplayTag& Zone = Pair.Key;
		if (!IsZoneUnder(Zone, Query.WithinZone) || Zone.MatchesAny(Query.ExcludedZones))
		{
			continue;
		}
		if (Query.bOnlyKnownZones && !IsZoneKnown(Zone))
		{
			continue;
		}

		bool bListsResource = false;
		float Available = 0.f;
		float Max = 0.f;
		for (const FZoneResourceStockState& Line : Pair.Value)
		{
			if (Line.Resource.MatchesTag(Query.Resource))
			{
				bListsResource = true;
				Available += Line.Amount;
				Max += Line.MaxAmount;
			}
		}
		if (!bListsResource || Available < Query.MinAmount)
		{
			continue;
		}

		UZoneDefinition* Def = GetZoneDefinition(Zone);
		if (Query.RequiredTraits.Num() > 0 && (!Def || !Def->ZoneTraits.HasAll(Query.RequiredTraits)))
		{
			continue;
		}

		const float Danger = GetDanger(Zone);
		if (Danger > Query.MaxDanger + ZoneResources::Epsilon)
		{
			continue;
		}

		FZoneResourceQueryResult& Result = Results.AddDefaulted_GetRef();
		Result.Zone = Zone;
		Result.Definition = Def;
		Result.Available = Available;
		Result.Fullness01 = Max > ZoneResources::Epsilon ? FMath::Clamp(Available / Max, 0.f, 1.f) : (Available > 0.f ? 1.f : 0.f);
		Result.TravelCost = Def ? Def->TravelCost : 0.f;
		Result.Danger01 = Danger;

		switch (Query.Sort)
		{
		case EZoneResourceSort::Nearest: Result.Score = Result.TravelCost; break;
		case EZoneResourceSort::Richest: Result.Score = -Available; break;
		case EZoneResourceSort::Safest: Result.Score = Danger; break;
		case EZoneResourceSort::Balanced:
		default:
			Result.Score = Result.TravelCost * Query.TravelWeight + Danger * Query.DangerWeight - Available * Query.AmountWeight;
			break;
		}
	}

	Results.Sort([](const FZoneResourceQueryResult& A, const FZoneResourceQueryResult& B)
	{
		if (!FMath::IsNearlyEqual(A.Score, B.Score))
		{
			return A.Score < B.Score;
		}
		return A.Zone.GetTagName().LexicalLess(B.Zone.GetTagName());
	});

	if (Query.MaxResults > 0 && Results.Num() > Query.MaxResults)
	{
		Results.SetNum(Query.MaxResults);
	}
	return Results;
}

bool UZoneResourceSubsystem::FindBestZoneWithResource(const FZoneResourceQuery& Query, FZoneResourceQueryResult& OutResult) const
{
	FZoneResourceQuery Single = Query;
	Single.MaxResults = 1;
	const TArray<FZoneResourceQueryResult> Results = FindZonesWithResource(Single);
	if (Results.Num() == 0)
	{
		OutResult = FZoneResourceQueryResult();
		return false;
	}
	OutResult = Results[0];
	return true;
}

FGameplayTagContainer UZoneResourceSubsystem::GetAllKnownResources() const
{
	FGameplayTagContainer Result;
	for (const TPair<FGameplayTag, TArray<FZoneResourceStockState>>& Pair : Stocks)
	{
		for (const FZoneResourceStockState& Line : Pair.Value)
		{
			Result.AddTag(Line.Resource);
		}
	}
	return Result;
}

void UZoneResourceSubsystem::SetRegenMultiplier(FGameplayTag Zone, FGameplayTag Resource, FName Source, float Multiplier)
{
	RegenMultipliers.RemoveAll([&](const FRegenMultiplier& M) { return M.Zone == Zone && M.Resource == Resource && M.Source == Source; });
	if (Zone.IsValid() && Resource.IsValid() && !FMath::IsNearlyEqual(Multiplier, 1.f))
	{
		FRegenMultiplier& Added = RegenMultipliers.AddDefaulted_GetRef();
		Added.Zone = Zone;
		Added.Resource = Resource;
		Added.Source = Source;
		Added.Value = FMath::Max(0.f, Multiplier);
	}
}

float UZoneResourceSubsystem::GetRegenMultiplier(FGameplayTag Zone, FGameplayTag Resource) const
{
	float Total = 1.f;
	for (const FRegenMultiplier& M : RegenMultipliers)
	{
		if (Zone.MatchesTag(M.Zone) && Resource.MatchesTag(M.Resource))
		{
			Total *= M.Value;
		}
	}
	return Total;
}

void UZoneResourceSubsystem::AdvanceDays(float Days)
{
	if (Days <= 0.f)
	{
		return;
	}

	// Collect first, change after: ChangeLine broadcasts.
	struct FPending { FGameplayTag Zone; FGameplayTag Resource; float Delta; };
	TArray<FPending> Pending;
	for (const TPair<FGameplayTag, TArray<FZoneResourceStockState>>& Pair : Stocks)
	{
		for (const FZoneResourceStockState& Line : Pair.Value)
		{
			if (Line.RegenPerDay <= 0.f)
			{
				continue;
			}
			float Delta = Line.RegenPerDay * Days * GetRegenMultiplier(Line.Zone, Line.Resource);
			if (Line.MaxAmount > 0.f)
			{
				Delta = FMath::Clamp(Line.MaxAmount - Line.Amount, 0.f, Delta);
			}
			if (Delta > ZoneResources::Epsilon)
			{
				Pending.Add({ Line.Zone, Line.Resource, Delta });
			}
		}
	}
	for (const FPending& P : Pending)
	{
		if (FZoneResourceStockState* Line = FindLine(P.Zone, P.Resource))
		{
			ChangeLine(*Line, P.Delta);
		}
	}

	FadeDangers(Days);
}

void UZoneResourceSubsystem::FadeDangers(float Days)
{
	const float Kept = FMath::Pow(1.f - FMath::Clamp(GetDefault<UZoneResourceSettings>()->DangerFadePerDay01, 0.f, 1.f), Days);
	TArray<FGameplayTag> Changed;
	for (FZoneDangerModifier& Mod : DangerModifiers)
	{
		if (Mod.bFades && Kept < 1.f)
		{
			Mod.Value *= Kept;
			Changed.AddUnique(Mod.Zone);
		}
	}
	DangerModifiers.RemoveAll([](const FZoneDangerModifier& Mod) { return Mod.bFades && FMath::Abs(Mod.Value) < 0.01f; });
	for (const FGameplayTag& Zone : Changed)
	{
		OnDangerChanged.Broadcast(Zone, GetDanger(Zone));
	}
}

void UZoneResourceSubsystem::ResetAllStocks()
{
	Stocks.Reset();
	DangerModifiers.Reset();
	KnownZones.Reset();
	for (const TPair<FGameplayTag, TObjectPtr<UZoneDefinition>>& Pair : Zones)
	{
		if (const UZoneDefinition* Def = Pair.Value.Get())
		{
			InitStocksFor(Def, /*bOverwrite*/ true);
			if (Def->bKnownAtStart)
			{
				KnownZones.AddTag(Def->ZoneTag);
			}
		}
	}
	OnStocksRestored.Broadcast();
}

// ---------------------------------------------------------------------------------------------
// Places

void UZoneResourceSubsystem::RegisterZoneVolume(AZoneVolume* Volume)
{
	if (Volume)
	{
		Volumes.RemoveAll([](const TWeakObjectPtr<AZoneVolume>& V) { return !V.IsValid(); });
		Volumes.AddUnique(Volume);
	}
}

void UZoneResourceSubsystem::UnregisterZoneVolume(AZoneVolume* Volume)
{
	Volumes.RemoveAll([Volume](const TWeakObjectPtr<AZoneVolume>& V) { return !V.IsValid() || V.Get() == Volume; });
}

FGameplayTag UZoneResourceSubsystem::FindZoneAtLocation(FVector Location) const
{
	const AZoneVolume* Best = nullptr;
	float BestSize = 0.f;
	for (const TWeakObjectPtr<AZoneVolume>& Weak : Volumes)
	{
		const AZoneVolume* Volume = Weak.Get();
		if (!Volume || !Volume->ZoneTag.IsValid() || !Volume->ContainsLocation(Location))
		{
			continue;
		}
		const float Size = Volume->GetBoxVolume();
		if (!Best || Volume->Priority > Best->Priority || (Volume->Priority == Best->Priority && Size < BestSize))
		{
			Best = Volume;
			BestSize = Size;
		}
	}
	return Best ? Best->ZoneTag : FGameplayTag();
}

TArray<AZoneVolume*> UZoneResourceSubsystem::GetVolumesOfZone(FGameplayTag Zone, bool bIncludeChildZones) const
{
	TArray<AZoneVolume*> Result;
	for (const TWeakObjectPtr<AZoneVolume>& Weak : Volumes)
	{
		AZoneVolume* Volume = Weak.Get();
		if (!Volume)
		{
			continue;
		}
		if (bIncludeChildZones ? Volume->ZoneTag.MatchesTag(Zone) : Volume->ZoneTag == Zone)
		{
			Result.Add(Volume);
		}
	}
	return Result;
}

// ---------------------------------------------------------------------------------------------
// Save

FZoneResourcesSaveData UZoneResourceSubsystem::ExportSaveData() const
{
	FZoneResourcesSaveData Data;
	for (const TPair<FGameplayTag, TArray<FZoneResourceStockState>>& Pair : Stocks)
	{
		Data.Stocks.Append(Pair.Value);
	}
	Data.DangerModifiers = DangerModifiers;
	Data.KnownZones = KnownZones;
	return Data;
}

void UZoneResourceSubsystem::ImportSaveData(const FZoneResourcesSaveData& Data)
{
	// Start from the authored values so zones added since the save still get their stocks.
	Stocks.Reset();
	KnownZones.Reset();
	for (const TPair<FGameplayTag, TObjectPtr<UZoneDefinition>>& Pair : Zones)
	{
		if (const UZoneDefinition* Def = Pair.Value.Get())
		{
			InitStocksFor(Def, /*bOverwrite*/ true);
		}
	}

	for (const FZoneResourceStockState& Saved : Data.Stocks)
	{
		if (!Saved.Zone.IsValid() || !Saved.Resource.IsValid())
		{
			continue;
		}
		FZoneResourceStockState* Line = FindLine(Saved.Zone, Saved.Resource);
		if (!Line)
		{
			Line = &Stocks.FindOrAdd(Saved.Zone).AddDefaulted_GetRef();
			Line->Zone = Saved.Zone;
			Line->Resource = Saved.Resource;
			Line->MaxAmount = Saved.MaxAmount;
			Line->RegenPerDay = Saved.RegenPerDay;
		}
		// Caps and regen come from the asset (balancing changes apply to old saves), the amount from the save.
		Line->Amount = FMath::Max(0.f, Saved.Amount);
	}

	DangerModifiers = Data.DangerModifiers;
	KnownZones = Data.KnownZones;
	for (const TPair<FGameplayTag, TObjectPtr<UZoneDefinition>>& Pair : Zones)
	{
		if (Pair.Value && Pair.Value->bKnownAtStart)
		{
			KnownZones.AddTag(Pair.Key);
		}
	}

	OnStocksRestored.Broadcast();
}

FInstancedStruct UZoneResourceSubsystem::CaptureState_Implementation() const
{
	return FInstancedStruct::Make(ExportSaveData());
}

void UZoneResourceSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FZoneResourcesSaveData* Data = InState.GetPtr<FZoneResourcesSaveData>())
	{
		ImportSaveData(*Data);
	}
}
