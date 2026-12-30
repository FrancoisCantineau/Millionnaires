#include "CreatureNestSubsystem.h"

#include "CreatureNestActor.h"
#include "CreatureNestSite.h"
#include "CreatureNestsLog.h"
#include "CreatureNestsSettings.h"
#include "CreatureNestsTags.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Event/GameplayEventBus.h"
#include "Time/GameClockSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "StructUtils/InstancedStruct.h"

bool UCreatureNestSubsystem::bDebugDraw = false;

namespace CreatureNestsPrivate
{
	/** Simulation steps never longer than this (game seconds): a big jump is cut in slices. */
	constexpr double MaxStepSeconds = 600.0;

	bool ZoneMatches(const FGameplayTag& NestZone, const FGameplayTag& Zone, bool bIncludeChildZones)
	{
		if (!Zone.IsValid())
		{
			return true;
		}
		return bIncludeChildZones ? NestZone.MatchesTag(Zone) : NestZone == Zone;
	}
}

// ---------------------------------------------------------------------------------------------
// Life
// ---------------------------------------------------------------------------------------------

void UCreatureNestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameClockSubsystem* Clock = Collection.InitializeDependency<UGameClockSubsystem>();
	Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("CreatureNests"), this);
	}
	if (Clock)
	{
		Clock->OnTimeRebased.AddDynamic(this, &UCreatureNestSubsystem::HandleClockRebased);
		bClockBound = true;
	}
	Rng.Initialize(static_cast<int32>(FDateTime::Now().GetTicks() & 0x7fffffff));
	LoadDefinitions();
}

void UCreatureNestSubsystem::Deinitialize()
{
	if (bClockBound)
	{
		if (UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr)
		{
			Clock->OnTimeRebased.RemoveDynamic(this, &UCreatureNestSubsystem::HandleClockRebased);
		}
		bClockBound = false;
	}
	Nests.Reset();
	Sites.Reset();
	NestActors.Reset();
	ZoneResolver = nullptr;
	ZoneNameResolver = nullptr;
	Super::Deinitialize();
}

UCreatureNestSubsystem* UCreatureNestSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UCreatureNestSubsystem>() : nullptr;
}

void UCreatureNestSubsystem::LoadDefinitions()
{
	Definitions.Reset();
	for (const TSoftObjectPtr<UCreatureNestDefinition>& Soft : GetDefault<UCreatureNestsSettings>()->Definitions)
	{
		if (UCreatureNestDefinition* Definition = Soft.LoadSynchronous())
		{
			Definitions.AddUnique(Definition);
		}
		else if (!Soft.IsNull())
		{
			UE_LOG(LogCreatureNests, Warning, TEXT("Nest definition %s could not be loaded."), *Soft.ToString());
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Tick
// ---------------------------------------------------------------------------------------------

TStatId UCreatureNestSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCreatureNestSubsystem, STATGROUP_Tickables);
}

ETickableTickType UCreatureNestSubsystem::GetTickableTickType() const
{
	return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional;
}

bool UCreatureNestSubsystem::IsTickable() const
{
	const UWorld* World = GetTickableGameObjectWorld();
	return World && World->IsGameWorld() && !World->IsPaused();
}

UWorld* UCreatureNestSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetWorld() : nullptr;
}

double UCreatureNestSubsystem::Now() const
{
	if (const UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr)
	{
		return Clock->GetGameTimeSeconds();
	}
	const UWorld* World = GetTickableGameObjectWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

double UCreatureNestSubsystem::HoursToSeconds(float Hours) const
{
	if (const UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr)
	{
		return Clock->HoursToGameSeconds(Hours);
	}
	return static_cast<double>(Hours) * 3600.0;
}

void UCreatureNestSubsystem::Tick(float DeltaTime)
{
	if (!bStartingNestsPlaced)
	{
		PlaceStartingNests();
	}
	if (bSitesDirty)
	{
		// Sites that began play before the zones around them (any order in a level): their zone is known now.
		bSitesDirty = false;
		AssignSites();
	}

	const double Time = Now();
	if (LastSimTime < 0.0 || Time < LastSimTime)
	{
		LastSimTime = Time;
	}
	const double Delta = Time - LastSimTime;
	LastSimTime = Time;
	if (Delta > 0.0 && GetDefault<UCreatureNestsSettings>()->bEnabled && PauseReasons.Num() == 0)
	{
		Simulate(Delta);
	}

	if (bDebugDraw && GEngine)
	{
		FString Text = FString::Printf(TEXT("Nests: %d   sites loaded: %d   actors: %d"), Nests.Num(), Sites.Num(), NestActors.Num());
		for (const TPair<FGameplayTag, float>& Pair : GetInfestedZones())
		{
			Text += FString::Printf(TEXT("\n  %s  pressure %.2f"), *Pair.Key.ToString(), Pair.Value);
		}
		for (const FCreatureNestState& Nest : Nests)
		{
			Text += FString::Printf(TEXT("\n  %s  %s  %s  growth %.2f  health %.2f  x%.2f  site %s%s"),
				Nest.Definition ? *Nest.Definition->GetName() : TEXT("?"), *Nest.Zone.ToString(),
				*StaticEnum<ECreatureNestStage>()->GetNameStringByValue(static_cast<int64>(Nest.Stage)),
				Nest.Growth, Nest.Health01, GetGrowthMultiplier(Nest.Id), *Nest.SiteId.ToString(), Nest.bKnown ? TEXT("  known") : TEXT(""));
		}
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(reinterpret_cast<UPTRINT>(this)), 0.f, FColor(190, 255, 150), Text);
	}
}

void UCreatureNestSubsystem::Simulate(double DeltaGameSeconds)
{
	// Slices: a long jump (AdvanceTime, sleeping) still spreads step by step.
	double Left = DeltaGameSeconds;
	double Time = Now() - DeltaGameSeconds;
	while (Left > 0.0)
	{
		const double Step = FMath::Min(Left, CreatureNestsPrivate::MaxStepSeconds);
		Left -= Step;
		Time += Step;

		TArray<TPair<int32, ECreatureNestStage>> StageChanges;
		TArray<FCreatureNestState> NewNests;
		for (int32 Index = 0; Index < Nests.Num(); ++Index)
		{
			FCreatureNestState& Nest = Nests[Index];
			const UCreatureNestDefinition* Definition = Nest.Definition;
			if (!Definition || !Nest.IsAlive())
			{
				continue;
			}
			const double GrowthSeconds = FMath::Max(HoursToSeconds(Definition->GrowthHours), 1.0);
			Nest.Growth = FMath::Min(1.f, Nest.Growth + static_cast<float>(Step / GrowthSeconds) * GetGrowthMultiplier(Nest.Id));
			const double HourSeconds = FMath::Max(HoursToSeconds(1.f), 1.0);
			Nest.Health01 = FMath::Min(1.f, Nest.Health01 + Definition->HealPerHour * static_cast<float>(Step / HourSeconds));

			const ECreatureNestStage Wanted = Definition->GetStageForGrowth(Nest.Growth);
			if (Wanted > Nest.Stage)
			{
				Nest.Stage = Wanted;
				StageChanges.Emplace(Index, Wanted);
				if (Wanted == ECreatureNestStage::Mature)
				{
					ScheduleSpread(Nest, Time);
				}
			}
			if (Nest.Stage == ECreatureNestStage::Mature && Nest.NextSpreadTime >= 0.0 && Time >= Nest.NextSpreadTime)
			{
				TrySpread(Nest, Time, NewNests);
				ScheduleSpread(Nest, Time);
			}
		}

		// Listeners after the loop: they may seed or hurt nests.
		TArray<FGuid> Changed;
		for (const TPair<int32, ECreatureNestStage>& Change : StageChanges)
		{
			Changed.Add(Nests[Change.Key].Id);
		}
		for (const FGuid& Id : Changed)
		{
			if (const FCreatureNestState* Nest = FindNestMutable(Id))
			{
				const FCreatureNestState Copy = *Nest;
				Notify(Copy, CreatureNestsTags::Event_Nest_Grew, static_cast<float>(Copy.Stage));
				if (Copy.Stage == ECreatureNestStage::Mature)
				{
					Notify(Copy, CreatureNestsTags::Event_Nest_Matured, 1.f);
				}
			}
		}
		for (FCreatureNestState& NewNest : NewNests)
		{
			const FGuid ParentId = NewNest.Id; // carried in Id until added
			NewNest.Id = FGuid::NewGuid();
			Nests.Add(NewNest);
			const FCreatureNestState Copy = NewNest;
			if (const FCreatureNestState* Parent = FindNestMutable(ParentId))
			{
				const FCreatureNestState ParentCopy = *Parent;
				Notify(ParentCopy, CreatureNestsTags::Event_Nest_Spread, 1.f, FName(*Copy.Id.ToString()));
			}
			Notify(Copy, CreatureNestsTags::Event_Nest_Seeded, 1.f);
			UE_LOG(LogCreatureNests, Log, TEXT("Nest spread to %s (generation %d)."), *Copy.Zone.ToString(), Copy.Generation);
		}
		if (NewNests.Num() > 0)
		{
			AssignSites();
		}
	}

	// Actors follow growth (scale) without an event each frame.
	for (const FCreatureNestState& Nest : Nests)
	{
		if (ACreatureNestActor* Actor = FindNestActor(Nest.Id))
		{
			Actor->ApplyState(Nest);
		}
	}
}

void UCreatureNestSubsystem::ScheduleSpread(FCreatureNestState& Nest, double Time)
{
	const FVector2D Interval = Nest.Definition ? Nest.Definition->SpreadIntervalHours : FVector2D(8.f, 8.f);
	const float Hours = Rng.FRandRange(FMath::Min(Interval.X, Interval.Y), FMath::Max(Interval.X, Interval.Y));
	Nest.NextSpreadTime = Time + HoursToSeconds(FMath::Max(Hours, 0.1f));
}

void UCreatureNestSubsystem::TrySpread(FCreatureNestState& Parent, double Time, TArray<FCreatureNestState>& OutNewNests)
{
	const UCreatureNestsSettings* Settings = GetDefault<UCreatureNestsSettings>();
	const UCreatureNestDefinition* Definition = Parent.Definition;
	if (!Definition || Nests.Num() + OutNewNests.Num() >= Settings->MaxNests || Rng.FRand() > Definition->SpreadChance)
	{
		return;
	}
	FGameplayTag Zone;
	if (!PickSpreadZone(Parent, Zone))
	{
		return;
	}
	for (const FCreatureNestState& Pending : OutNewNests)
	{
		if (Pending.Zone == Zone)
		{
			return; // one new nest per zone per step
		}
	}
	UCreatureNestDefinition* ChildDefinition = Definition->SpreadAs.IsNull() ? Parent.Definition.Get() : Definition->SpreadAs.LoadSynchronous();
	if (!ChildDefinition)
	{
		return;
	}
	Definitions.AddUnique(ChildDefinition);

	FCreatureNestState Child;
	Child.Id = Parent.Id; // replaced by a new id once added (carries the parent meanwhile)
	Child.Definition = ChildDefinition;
	Child.Zone = Zone;
	Child.Growth = 0.f;
	Child.Health01 = 1.f;
	Child.Stage = ECreatureNestStage::Seed;
	Child.bKnown = false;
	Child.Generation = Parent.Generation + 1;
	OutNewNests.Add(Child);
}

bool UCreatureNestSubsystem::PickSpreadZone(const FCreatureNestState& Parent, FGameplayTag& OutZone)
{
	const UCreatureNestsSettings* Settings = GetDefault<UCreatureNestsSettings>();
	const bool bSameRoom = CountNestsInZone(Parent.Zone) < Settings->MaxNestsPerZone;

	TArray<FGameplayTag> Linked;
	for (const FGameplayTag& Zone : GetLinkedZones(Parent.Zone))
	{
		if (CountNestsInZone(Zone) < Settings->MaxNestsPerZone)
		{
			Linked.Add(Zone);
		}
	}

	const float SameChance = Parent.Definition ? Parent.Definition->SameZoneChance : 0.5f;
	if (bSameRoom && (Linked.Num() == 0 || Rng.FRand() < SameChance))
	{
		OutZone = Parent.Zone;
		return true;
	}
	if (Linked.Num() > 0)
	{
		OutZone = Linked[Rng.RandHelper(Linked.Num())];
		return true;
	}
	return false;
}

TArray<FGameplayTag> UCreatureNestSubsystem::GetLinkedZones(FGameplayTag Zone) const
{
	TArray<FGameplayTag> Result;
	if (!Zone.IsValid())
	{
		return Result;
	}
	for (const FCreatureNestZoneLink& Link : GetDefault<UCreatureNestsSettings>()->ZoneLinks)
	{
		if (!Link.A.IsValid() || !Link.B.IsValid())
		{
			continue;
		}
		// A nest in Zone.Technical.Ducts.North uses the links of Zone.Technical.Ducts.
		if (Zone.MatchesTag(Link.A) && !Link.B.MatchesTag(Zone))
		{
			Result.AddUnique(Link.B);
		}
		else if (Zone.MatchesTag(Link.B) && !Link.A.MatchesTag(Zone))
		{
			Result.AddUnique(Link.A);
		}
	}
	return Result;
}

int32 UCreatureNestSubsystem::CountNestsInZone(const FGameplayTag& Zone) const
{
	int32 Count = 0;
	for (const FCreatureNestState& Nest : Nests)
	{
		Count += (Nest.IsAlive() && Nest.Zone.MatchesTag(Zone)) ? 1 : 0;
	}
	return Count;
}

void UCreatureNestSubsystem::PlaceStartingNests()
{
	bStartingNestsPlaced = true;
	for (const FCreatureNestStart& Start : GetDefault<UCreatureNestsSettings>()->StartingNests)
	{
		UCreatureNestDefinition* Definition = Start.Definition.LoadSynchronous();
		if (!Definition || !Start.Zone.IsValid())
		{
			continue;
		}
		for (int32 Index = 0; Index < Start.Count; ++Index)
		{
			SeedNest(Definition, Start.Zone, Start.Growth, NAME_None, Start.bKnown);
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Reading
// ---------------------------------------------------------------------------------------------

FCreatureNestState* UCreatureNestSubsystem::FindNestMutable(const FGuid& NestId)
{
	return Nests.FindByPredicate([&NestId](const FCreatureNestState& Nest) { return Nest.Id == NestId; });
}

bool UCreatureNestSubsystem::GetNest(FGuid NestId, FCreatureNestState& OutNest) const
{
	const FCreatureNestState* Found = Nests.FindByPredicate([&NestId](const FCreatureNestState& Nest) { return Nest.Id == NestId; });
	if (Found)
	{
		OutNest = *Found;
	}
	return Found != nullptr;
}

TArray<FCreatureNestState> UCreatureNestSubsystem::GetNestsInZone(FGameplayTag Zone, bool bIncludeChildZones, bool bKnownOnly) const
{
	TArray<FCreatureNestState> Result;
	for (const FCreatureNestState& Nest : Nests)
	{
		if (Nest.IsAlive() && (!bKnownOnly || Nest.bKnown) && CreatureNestsPrivate::ZoneMatches(Nest.Zone, Zone, bIncludeChildZones))
		{
			Result.Add(Nest);
		}
	}
	return Result;
}

float UCreatureNestSubsystem::GetZonePressure(FGameplayTag Zone, bool bIncludeChildZones, bool bKnownOnly) const
{
	float Pressure = 0.f;
	for (const FCreatureNestState& Nest : Nests)
	{
		if (Nest.Definition && Nest.IsAlive() && (!bKnownOnly || Nest.bKnown) && CreatureNestsPrivate::ZoneMatches(Nest.Zone, Zone, bIncludeChildZones))
		{
			Pressure += Nest.Definition->GetPressure(Nest.Stage);
		}
	}
	return Pressure;
}

TMap<FGameplayTag, float> UCreatureNestSubsystem::GetInfestedZones(bool bKnownOnly) const
{
	TMap<FGameplayTag, float> Result;
	for (const FCreatureNestState& Nest : Nests)
	{
		if (Nest.Definition && Nest.IsAlive() && Nest.Zone.IsValid() && (!bKnownOnly || Nest.bKnown))
		{
			Result.FindOrAdd(Nest.Zone) += Nest.Definition->GetPressure(Nest.Stage);
		}
	}
	return Result;
}

FText UCreatureNestSubsystem::GetZoneDisplayName(FGameplayTag Zone) const
{
	if (ZoneNameResolver && Zone.IsValid())
	{
		const FText Name = ZoneNameResolver(Zone);
		if (!Name.IsEmpty())
		{
			return Name;
		}
	}
	FString Name = Zone.ToString();
	int32 Dot = INDEX_NONE;
	if (Name.FindLastChar(TEXT('.'), Dot))
	{
		Name.RightChopInline(Dot + 1);
	}
	return FText::FromString(Name);
}

float UCreatureNestSubsystem::GetMaxHealth(const FCreatureNestState& Nest)
{
	return Nest.Definition ? Nest.Definition->GetMaxHealth(Nest.Growth) : 1.f;
}

float UCreatureNestSubsystem::GetGrowthMultiplier(FGuid NestId) const
{
	float Multiplier = GetDefault<UCreatureNestsSettings>()->GlobalGrowthMultiplier;
	if (const TMap<FName, float>* Own = NestModifiers.Find(NestId))
	{
		for (const TPair<FName, float>& Pair : *Own)
		{
			Multiplier *= Pair.Value;
		}
	}
	const FCreatureNestState* Nest = Nests.FindByPredicate([&NestId](const FCreatureNestState& Entry) { return Entry.Id == NestId; });
	if (Nest)
	{
		for (const TPair<FGameplayTag, TMap<FName, float>>& Zone : ZoneModifiers)
		{
			if (Nest->Zone.MatchesTag(Zone.Key))
			{
				for (const TPair<FName, float>& Pair : Zone.Value)
				{
					Multiplier *= Pair.Value;
				}
			}
		}
	}
	return FMath::Max(Multiplier, 0.f);
}

// ---------------------------------------------------------------------------------------------
// Control
// ---------------------------------------------------------------------------------------------

FGuid UCreatureNestSubsystem::SeedNest(UCreatureNestDefinition* Definition, FGameplayTag Zone, float Growth, FName SiteId, bool bKnown)
{
	if (!Definition)
	{
		return FGuid();
	}
	if (!Zone.IsValid() && !SiteId.IsNone())
	{
		if (const ACreatureNestSite* Site = FindSite(SiteId))
		{
			Zone = Site->GetZone();
		}
	}
	Definitions.AddUnique(Definition);

	FCreatureNestState Nest;
	Nest.Id = FGuid::NewGuid();
	Nest.Definition = Definition;
	Nest.Zone = Zone;
	Nest.SiteId = SiteId;
	Nest.Growth = FMath::Clamp(Growth, 0.f, 1.f);
	Nest.Health01 = 1.f;
	Nest.Stage = Definition->GetStageForGrowth(Nest.Growth);
	Nest.bKnown = bKnown;
	if (Nest.Stage == ECreatureNestStage::Mature)
	{
		ScheduleSpread(Nest, Now());
	}
	Nests.Add(Nest);

	UE_LOG(LogCreatureNests, Log, TEXT("Nest %s laid in %s (growth %.2f, site %s)."), *Definition->GetName(), *Zone.ToString(), Nest.Growth, *SiteId.ToString());
	if (Nest.SiteId.IsNone())
	{
		AssignSites();
	}
	else
	{
		SyncNestVisual(Nest);
	}
	if (const FCreatureNestState* Added = FindNestMutable(Nest.Id))
	{
		const FCreatureNestState Copy = *Added;
		Notify(Copy, CreatureNestsTags::Event_Nest_Seeded, 0.f);
	}
	return Nest.Id;
}

bool UCreatureNestSubsystem::DamageNest(FGuid NestId, float Amount, FGameplayTag DamageKind, AActor* Instigator, FVector Location)
{
	FCreatureNestState* Nest = FindNestMutable(NestId);
	if (!Nest || !Nest->IsAlive() || !Nest->Definition || Amount <= 0.f)
	{
		return false;
	}
	const FGameplayTag Kind = DamageKind.IsValid() ? DamageKind : CreatureNestsTags::Damage_Impact;
	const float Damage = Amount * Nest->Definition->GetDamageMultiplier(Kind);
	return Damage > 0.f && ApplyFinalDamage(NestId, Damage, Kind, Instigator, Location);
}

bool UCreatureNestSubsystem::ApplyFinalDamage(const FGuid& NestId, float Damage, const FGameplayTag& Kind, AActor* Instigator, const FVector& Location)
{
	FCreatureNestState* Nest = FindNestMutable(NestId);
	if (!Nest || !Nest->IsAlive() || !Nest->Definition)
	{
		return false;
	}
	const float MaxHealth = FMath::Max(GetMaxHealth(*Nest), 1.f);
	Nest->Health01 = FMath::Max(0.f, Nest->Health01 - Damage / MaxHealth);
	// Something hurting it is something that found it.
	const bool bNewlyKnown = !Nest->bKnown && Instigator != nullptr;
	Nest->bKnown = Nest->bKnown || Instigator != nullptr;

	FCreatureNestHit Hit;
	Hit.Damage = Damage;
	Hit.DamageKind = Kind;
	Hit.Instigator = Instigator;
	Hit.bKilled = Nest->Health01 <= 0.f;
	Hit.Location = Location;
	if (Location.IsZero())
	{
		if (const ACreatureNestActor* Actor = FindNestActor(NestId))
		{
			Hit.Location = Actor->GetActorLocation();
		}
	}

	if (Hit.bKilled)
	{
		Nest->Stage = ECreatureNestStage::Destroyed;
	}
	const FCreatureNestState Copy = *Nest;
	if (ACreatureNestActor* Actor = FindNestActor(NestId))
	{
		Actor->NotifyHurt(Hit);
	}
	OnNestHurt.Broadcast(Copy, Hit);
	OnNestHurtNative.Broadcast(Copy, Hit);
	if (bNewlyKnown)
	{
		Notify(Copy, CreatureNestsTags::Event_Nest_Discovered, 0.f, NAME_None, Instigator);
	}

	const UWorld* World = GetTickableGameObjectWorld();
	const double RealNow = World ? World->GetRealTimeSeconds() : 0.0;
	if (Hit.bKilled)
	{
		UE_LOG(LogCreatureNests, Log, TEXT("Nest %s in %s destroyed (%s)."), *Copy.Definition->GetName(), *Copy.Zone.ToString(), *Kind.ToString());
		const float WasMature = Copy.Growth >= 1.f ? 1.f : 0.f;
		Notify(Copy, CreatureNestsTags::Event_Nest_Destroyed, WasMature, NAME_None, Instigator, Kind);
		if (ACreatureNestSite* Site = FindSite(Copy.SiteId))
		{
			Site->ClearNest(true, Kind);
		}
		RemoveDestroyed();
		return true;
	}
	if (FCreatureNestState* Again = FindNestMutable(NestId); Again && RealNow - Again->LastDamagedEventTime >= GetDefault<UCreatureNestsSettings>()->DamagedEventInterval)
	{
		Again->LastDamagedEventTime = RealNow;
		const FCreatureNestState Latest = *Again;
		Notify(Latest, CreatureNestsTags::Event_Nest_Damaged, Latest.Health01, NAME_None, Instigator, Kind);
	}
	return false;
}

int32 UCreatureNestSubsystem::DamageNestsInZone(FGameplayTag Zone, float Amount, FGameplayTag DamageKind, int32 MaxNests, bool bIncludeChildZones)
{
	TArray<FCreatureNestState> Targets = GetNestsInZone(Zone, bIncludeChildZones, false);
	// Biggest first: a purge goes for the mature ones.
	Targets.Sort([](const FCreatureNestState& A, const FCreatureNestState& B) { return A.Growth > B.Growth; });
	if (MaxNests >= 0 && Targets.Num() > MaxNests)
	{
		Targets.SetNum(MaxNests);
	}
	int32 Killed = 0;
	for (const FCreatureNestState& Target : Targets)
	{
		Killed += DamageNest(Target.Id, Amount, DamageKind, nullptr, FVector::ZeroVector) ? 1 : 0;
	}
	return Killed;
}

void UCreatureNestSubsystem::DestroyNest(FGuid NestId, FGameplayTag DamageKind)
{
	if (FCreatureNestState* Nest = FindNestMutable(NestId); Nest && Nest->IsAlive())
	{
		// Resistances skipped: listeners see a normal death, even by a kind the nest is immune to.
		const FGameplayTag Kind = DamageKind.IsValid() ? DamageKind : CreatureNestsTags::Damage_Purge;
		ApplyFinalDamage(NestId, FMath::Max(GetMaxHealth(*Nest), 1.f) + 1.f, Kind, nullptr, FVector::ZeroVector);
	}
}

void UCreatureNestSubsystem::MarkNestKnown(FGuid NestId)
{
	FCreatureNestState* Nest = FindNestMutable(NestId);
	if (!Nest || Nest->bKnown || !Nest->IsAlive())
	{
		return;
	}
	Nest->bKnown = true;
	const FCreatureNestState Copy = *Nest;
	Notify(Copy, CreatureNestsTags::Event_Nest_Discovered, 0.f);
}

int32 UCreatureNestSubsystem::MarkZoneNestsKnown(FGameplayTag Zone, bool bIncludeChildZones)
{
	TArray<FGuid> NewOnes;
	for (const FCreatureNestState& Nest : Nests)
	{
		if (Nest.IsAlive() && !Nest.bKnown && CreatureNestsPrivate::ZoneMatches(Nest.Zone, Zone, bIncludeChildZones))
		{
			NewOnes.Add(Nest.Id);
		}
	}
	for (const FGuid& Id : NewOnes)
	{
		MarkNestKnown(Id);
	}
	return NewOnes.Num();
}

void UCreatureNestSubsystem::SetNestGrowthModifier(FGuid NestId, FName Source, float Multiplier)
{
	if (FMath::IsNearlyEqual(Multiplier, 1.f))
	{
		if (TMap<FName, float>* Own = NestModifiers.Find(NestId))
		{
			Own->Remove(Source);
			if (Own->Num() == 0)
			{
				NestModifiers.Remove(NestId);
			}
		}
		return;
	}
	NestModifiers.FindOrAdd(NestId).Add(Source, FMath::Max(Multiplier, 0.f));
}

void UCreatureNestSubsystem::SetZoneGrowthModifier(FGameplayTag Zone, FName Source, float Multiplier)
{
	if (!Zone.IsValid())
	{
		return;
	}
	if (FMath::IsNearlyEqual(Multiplier, 1.f))
	{
		if (TMap<FName, float>* Own = ZoneModifiers.Find(Zone))
		{
			Own->Remove(Source);
			if (Own->Num() == 0)
			{
				ZoneModifiers.Remove(Zone);
			}
		}
		return;
	}
	ZoneModifiers.FindOrAdd(Zone).Add(Source, FMath::Max(Multiplier, 0.f));
}

void UCreatureNestSubsystem::SetPaused(FName Reason, bool bPaused)
{
	if (bPaused)
	{
		PauseReasons.Add(Reason);
	}
	else
	{
		PauseReasons.Remove(Reason);
	}
}

void UCreatureNestSubsystem::AdvanceHours(float Hours)
{
	if (Hours > 0.f)
	{
		// Simulate counts back from now: the slices end at the current time.
		Simulate(HoursToSeconds(Hours));
	}
}

void UCreatureNestSubsystem::ResetNests()
{
	for (FCreatureNestState& Nest : Nests)
	{
		if (ACreatureNestSite* Site = FindSite(Nest.SiteId))
		{
			Site->ClearNest(false, FGameplayTag());
		}
	}
	Nests.Reset();
	NestModifiers.Reset();
	SeededSites.Reset();
	bStartingNestsPlaced = false;
	bSitesDirty = true;
	LastSimTime = -1.0;
	OnNestsRestoredNative.Broadcast();
}

void UCreatureNestSubsystem::RemoveDestroyed()
{
	for (int32 Index = Nests.Num() - 1; Index >= 0; --Index)
	{
		if (!Nests[Index].IsAlive())
		{
			NestModifiers.Remove(Nests[Index].Id);
			Nests.RemoveAt(Index);
		}
	}
	// A free site may take a waiting abstract nest.
	AssignSites();
}

// ---------------------------------------------------------------------------------------------
// Sites and actors
// ---------------------------------------------------------------------------------------------

void UCreatureNestSubsystem::RegisterSite(ACreatureNestSite* Site)
{
	if (!Site)
	{
		return;
	}
	const FName Id = Site->GetSiteId();
	Sites.Add(Id, Site);
	bSitesDirty = true;

	// Its own starting nest, once per game.
	if (!SeededSites.Contains(Id) && !Site->StartingNest.IsNull())
	{
		SeededSites.Add(Id);
		const bool bTaken = Nests.ContainsByPredicate([&Id](const FCreatureNestState& Nest) { return Nest.SiteId == Id; });
		if (!bTaken)
		{
			if (UCreatureNestDefinition* Definition = Site->StartingNest.LoadSynchronous())
			{
				SeedNest(Definition, Site->GetZone(), Site->StartingGrowth, Id, Site->bStartingKnown);
				return; // SeedNest synced the site
			}
		}
	}
	AssignSites();
	SyncSite(Site);
}

void UCreatureNestSubsystem::UnregisterSite(ACreatureNestSite* Site)
{
	if (!Site)
	{
		return;
	}
	const FName Id = Site->GetSiteId();
	if (const TWeakObjectPtr<ACreatureNestSite>* Found = Sites.Find(Id); Found && Found->Get() == Site)
	{
		Sites.Remove(Id);
	}
}

ACreatureNestSite* UCreatureNestSubsystem::FindSite(FName SiteId) const
{
	if (SiteId.IsNone())
	{
		return nullptr;
	}
	const TWeakObjectPtr<ACreatureNestSite>* Found = Sites.Find(SiteId);
	return Found ? Found->Get() : nullptr;
}

void UCreatureNestSubsystem::AssignSites()
{
	// Every abstract nest takes a free loaded site of its zone (first one found, stable order).
	TSet<FName> Taken;
	for (const FCreatureNestState& Nest : Nests)
	{
		if (Nest.IsAlive() && !Nest.SiteId.IsNone())
		{
			Taken.Add(Nest.SiteId);
		}
	}
	TArray<FName> SiteIds;
	Sites.GetKeys(SiteIds);
	SiteIds.Sort(FNameLexicalLess());

	bool bZonesCompleted = false;
	for (FCreatureNestState& Nest : Nests)
	{
		if (Nest.IsAlive() && !Nest.SiteId.IsNone() && !Nest.Zone.IsValid())
		{
			// Laid by its site before the site knew its zone.
			const ACreatureNestSite* Site = FindSite(Nest.SiteId);
			Nest.Zone = Site ? Site->GetZone() : FGameplayTag();
			bZonesCompleted |= Nest.Zone.IsValid();
		}
		if (!Nest.IsAlive() || !Nest.SiteId.IsNone() || !Nest.Zone.IsValid())
		{
			continue;
		}
		for (const FName& SiteId : SiteIds)
		{
			const ACreatureNestSite* Site = FindSite(SiteId);
			if (!Site || Taken.Contains(SiteId) || !Site->AcceptsDefinition(Nest.Definition))
			{
				continue;
			}
			const FGameplayTag SiteZone = Site->GetZone();
			if (SiteZone.IsValid() && SiteZone.MatchesTag(Nest.Zone))
			{
				Nest.SiteId = SiteId;
				Nest.Zone = SiteZone; // more precise if the site is in a child zone
				Taken.Add(SiteId);
				break;
			}
		}
	}
	for (const FName& SiteId : SiteIds)
	{
		SyncSite(FindSite(SiteId));
	}
	if (bZonesCompleted)
	{
		OnNestsRestoredNative.Broadcast();
	}
}

void UCreatureNestSubsystem::SyncSite(ACreatureNestSite* Site)
{
	if (!Site)
	{
		return;
	}
	const FName Id = Site->GetSiteId();
	const FCreatureNestState* Nest = Nests.FindByPredicate([&Id](const FCreatureNestState& Entry) { return Entry.IsAlive() && Entry.SiteId == Id; });
	if (Nest)
	{
		Site->ShowNest(*Nest);
	}
	else if (Site->GetHostedNest().IsValid())
	{
		Site->ClearNest(false, FGameplayTag());
	}
}

void UCreatureNestSubsystem::SyncNestVisual(const FCreatureNestState& Nest)
{
	if (ACreatureNestSite* Site = FindSite(Nest.SiteId))
	{
		SyncSite(Site);
	}
}

void UCreatureNestSubsystem::RegisterNestActor(ACreatureNestActor* Actor)
{
	if (Actor)
	{
		NestActors.AddUnique(Actor);
	}
}

void UCreatureNestSubsystem::UnregisterNestActor(ACreatureNestActor* Actor)
{
	NestActors.RemoveAll([Actor](const TWeakObjectPtr<ACreatureNestActor>& Entry) { return !Entry.IsValid() || Entry.Get() == Actor; });
}

ACreatureNestActor* UCreatureNestSubsystem::FindNestActor(FGuid NestId) const
{
	for (const TWeakObjectPtr<ACreatureNestActor>& Entry : NestActors)
	{
		ACreatureNestActor* Actor = Entry.Get();
		if (Actor && !Actor->IsDying() && Actor->GetNestId() == NestId)
		{
			return Actor;
		}
	}
	return nullptr;
}

TArray<ACreatureNestActor*> UCreatureNestSubsystem::GetNestActors() const
{
	TArray<ACreatureNestActor*> Result;
	for (const TWeakObjectPtr<ACreatureNestActor>& Entry : NestActors)
	{
		if (ACreatureNestActor* Actor = Entry.Get(); Actor && !Actor->IsDying())
		{
			Result.Add(Actor);
		}
	}
	return Result;
}

TArray<ACreatureNestActor*> UCreatureNestSubsystem::GetNestActorsInRadius(const FVector& Location, float Radius) const
{
	TArray<ACreatureNestActor*> Result;
	const float RadiusSq = FMath::Square(FMath::Max(Radius, 0.f));
	for (ACreatureNestActor* Actor : GetNestActors())
	{
		if (FVector::DistSquared(Actor->GetActorLocation(), Location) <= RadiusSq)
		{
			Result.Add(Actor);
		}
	}
	return Result;
}

void UCreatureNestSubsystem::NotifyCreatureSpawned(ACreatureNestActor* Nest, APawn* Creature)
{
	if (!Nest)
	{
		return;
	}
	FCreatureNestState State;
	if (GetNest(Nest->GetNestId(), State))
	{
		Notify(State, CreatureNestsTags::Event_Nest_CreatureSpawned, 1.f, NAME_None, Creature);
	}
}

// ---------------------------------------------------------------------------------------------
// Events, clock
// ---------------------------------------------------------------------------------------------

void UCreatureNestSubsystem::Notify(const FCreatureNestState& Nest, const FGameplayTag& EventTag, float Magnitude, FName Name, AActor* Instigator, FGameplayTag ExtraTag)
{
	// A dead nest keeps its actor until ClearNest plays its death (also when the blow that found it killed it).
	if (Nest.IsAlive())
	{
		SyncNestVisual(Nest);
	}
	OnNestChanged.Broadcast(Nest, EventTag);
	OnNestChangedNative.Broadcast(Nest, EventTag);

	UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus || !EventTag.IsValid())
	{
		return;
	}
	FEventContext Context;
	Context.EventTag = EventTag;
	Context.Magnitude = Magnitude;
	Context.Name = Name.IsNone() ? FName(*Nest.Id.ToString()) : Name;
	Context.Payload = Nest.Definition.Get();
	Context.Instigator = Instigator;
	if (Nest.Zone.IsValid())
	{
		Context.AdditionalTags.AddTag(Nest.Zone);
	}
	if (Nest.Definition && Nest.Definition->Kind.IsValid())
	{
		Context.AdditionalTags.AddTag(Nest.Definition->Kind);
	}
	if (ExtraTag.IsValid())
	{
		Context.AdditionalTags.AddTag(ExtraTag);
	}
	if (ACreatureNestSite* Site = FindSite(Nest.SiteId))
	{
		Context.Location = Site->GetActorLocation();
		Context.Sender = Site;
	}
	const UWorld* World = GetTickableGameObjectWorld();
	Context.WorldTimeSeconds = World ? World->GetTimeSeconds() : 0.0;
	Bus->Broadcast(EventTag, Context);
}

void UCreatureNestSubsystem::HandleClockRebased(double Delta)
{
	for (FCreatureNestState& Nest : Nests)
	{
		if (Nest.NextSpreadTime >= 0.0)
		{
			Nest.NextSpreadTime += Delta;
		}
	}
	if (LastSimTime >= 0.0)
	{
		LastSimTime += Delta;
	}
}

// ---------------------------------------------------------------------------------------------
// Save
// ---------------------------------------------------------------------------------------------

FInstancedStruct UCreatureNestSubsystem::CaptureState_Implementation() const
{
	const double Time = Now();
	FCreatureNestsSaveData Data;
	for (const FCreatureNestState& Nest : Nests)
	{
		if (!Nest.Definition || !Nest.IsAlive())
		{
			continue;
		}
		FCreatureNestSave Saved;
		Saved.Id = Nest.Id;
		Saved.Definition = Nest.Definition.Get();
		Saved.Zone = Nest.Zone;
		Saved.SiteId = Nest.SiteId;
		Saved.Growth = Nest.Growth;
		Saved.Health01 = Nest.Health01;
		Saved.bKnown = Nest.bKnown;
		Saved.Generation = Nest.Generation;
		Saved.NextSpreadIn = Nest.NextSpreadTime >= 0.0 ? Nest.NextSpreadTime - Time : -1.0;
		Data.Nests.Add(Saved);
	}
	Data.bStartingNestsPlaced = bStartingNestsPlaced;
	Data.SeededSites = SeededSites.Array();
	return FInstancedStruct::Make(Data);
}

void UCreatureNestSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FCreatureNestsSaveData* Data = InState.GetPtr<FCreatureNestsSaveData>();
	if (!Data)
	{
		return;
	}
	// Clear what the sites show now, then rebuild from the save.
	for (const TPair<FName, TWeakObjectPtr<ACreatureNestSite>>& Pair : Sites)
	{
		if (ACreatureNestSite* Site = Pair.Value.Get())
		{
			Site->ClearNest(false, FGameplayTag());
		}
	}
	const double Time = Now();
	Nests.Reset();
	NestModifiers.Reset();
	for (const FCreatureNestSave& Saved : Data->Nests)
	{
		UCreatureNestDefinition* Definition = Saved.Definition.LoadSynchronous();
		if (!Definition)
		{
			continue;
		}
		Definitions.AddUnique(Definition);
		FCreatureNestState Nest;
		Nest.Id = Saved.Id.IsValid() ? Saved.Id : FGuid::NewGuid();
		Nest.Definition = Definition;
		Nest.Zone = Saved.Zone;
		Nest.SiteId = Saved.SiteId;
		Nest.Growth = FMath::Clamp(Saved.Growth, 0.f, 1.f);
		Nest.Health01 = FMath::Clamp(Saved.Health01, 0.01f, 1.f);
		Nest.Stage = Definition->GetStageForGrowth(Nest.Growth);
		Nest.bKnown = Saved.bKnown;
		Nest.Generation = Saved.Generation;
		Nest.NextSpreadTime = Saved.NextSpreadIn >= 0.0 ? Time + Saved.NextSpreadIn : -1.0;
		if (Nest.Stage == ECreatureNestStage::Mature && Nest.NextSpreadTime < 0.0)
		{
			ScheduleSpread(Nest, Time);
		}
		Nests.Add(Nest);
	}
	bStartingNestsPlaced = Data->bStartingNestsPlaced;
	SeededSites.Reset();
	SeededSites.Append(Data->SeededSites);
	LastSimTime = Time;
	AssignSites();
	OnNestsRestoredNative.Broadcast();
}
