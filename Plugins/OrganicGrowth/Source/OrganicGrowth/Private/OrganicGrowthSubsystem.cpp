#include "OrganicGrowthSubsystem.h"

#include "OrganicGrowthModule.h"
#include "OrganicGrowthSettings.h"
#include "OrganicGrowthTags.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Event/GameplayEventBus.h"
#include "Time/GameClockSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "StructUtils/InstancedStruct.h"

UOrganicGrowthSubsystem* UOrganicGrowthSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UOrganicGrowthSubsystem>() : nullptr;
}

void UOrganicGrowthSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// Subsystem init order is not guaranteed: make sure what we use exists first.
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Collection.InitializeDependency<UGameplayEventBus>();
	UGameClockSubsystem* GameClock = Collection.InitializeDependency<UGameClockSubsystem>();
	Super::Initialize(Collection);

	BuildFromSettings();

	Clock = GameClock;
	if (GameClock)
	{
		GameClock->OnTimeRebased.AddDynamic(this, &UOrganicGrowthSubsystem::HandleClockRebased);
	}
	ScheduleNextStep();

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("OrganicGrowth"), this);
	}
}

void UOrganicGrowthSubsystem::Deinitialize()
{
	if (UGameClockSubsystem* GameClock = Clock.Get())
	{
		GameClock->OnTimeRebased.RemoveDynamic(this, &UOrganicGrowthSubsystem::HandleClockRebased);
		if (StepHandle > 0)
		{
			GameClock->CancelScheduled(StepHandle);
		}
	}
	StepHandle = 0;
	Clock.Reset();
	Super::Deinitialize();
}

// ---- Setup ------------------------------------------------------------------------------------

void UOrganicGrowthSubsystem::BuildFromSettings()
{
	const UOrganicGrowthSettings* Settings = UOrganicGrowthSettings::Get();
	Areas.Reset();
	Hearts.Reset();
	Cleared.Reset();
	OpenedBreaches.Reset();

	for (const FGrowthAreaConfig& Config : Settings->Areas)
	{
		if (!Config.Area.IsValid())
		{
			continue;
		}
		FArea& Area = FindOrAddArea(Config.Area);
		Area.RateMultiplier = FMath::Max(0.f, Config.RateMultiplier);
		Area.MaxLevel = FMath::Clamp(Config.MaxLevel, 0.f, 1.f);
		Area.StartLevel = FMath::Clamp(Config.StartLevel, 0.f, Area.MaxLevel);
		Area.Level = Area.StartLevel;
		AddNeighbours(Config.Area, Config.Neighbours);
	}
	for (const FGrowthHeartSeed& Seed : Settings->StartingHearts)
	{
		if (!Seed.HeartId.IsNone() && Seed.Area.IsValid())
		{
			FindOrAddArea(Seed.Area);
			Hearts.Add(Seed.HeartId, FHeart{ Seed.Area, false });
		}
	}
	for (TPair<FGameplayTag, FArea>& Pair : Areas)
	{
		UpdateStage(Pair.Key, Pair.Value, false);
	}
}

UOrganicGrowthSubsystem::FArea& UOrganicGrowthSubsystem::FindOrAddArea(const FGameplayTag& Area)
{
	if (FArea* Existing = Areas.Find(Area))
	{
		return *Existing;
	}
	return Areas.Add(Area, FArea());
}

const UOrganicGrowthSubsystem::FArea* UOrganicGrowthSubsystem::FindAreaOrParent(const FGameplayTag& Zone) const
{
	FGameplayTag Current = Zone;
	while (Current.IsValid())
	{
		if (const FArea* Found = Areas.Find(Current))
		{
			return Found;
		}
		Current = Current.RequestDirectParent();
	}
	return nullptr;
}

void UOrganicGrowthSubsystem::AddNeighbours(FGameplayTag Area, const FGameplayTagContainer& Neighbours)
{
	if (!Area.IsValid())
	{
		return;
	}
	for (const FGameplayTag& Neighbour : Neighbours)
	{
		if (!Neighbour.IsValid() || Neighbour == Area)
		{
			continue;
		}
		FindOrAddArea(Area).Neighbours.AddTag(Neighbour);
		FindOrAddArea(Neighbour).Neighbours.AddTag(Area);
	}
}

void UOrganicGrowthSubsystem::ResetGrowth()
{
	BuildFromSettings();
	OnGrowthRestored.Broadcast();
	OnGrowthChanged.Broadcast();
}

// ---- Time -------------------------------------------------------------------------------------

double UOrganicGrowthSubsystem::Now() const
{
	const UGameClockSubsystem* GameClock = Clock.Get();
	return GameClock ? GameClock->GetGameTimeSeconds() : 0.0;
}

double UOrganicGrowthSubsystem::HoursToSeconds(float Hours) const
{
	const UGameClockSubsystem* GameClock = Clock.Get();
	return GameClock ? GameClock->HoursToGameSeconds(Hours) : Hours * 3600.0;
}

void UOrganicGrowthSubsystem::ScheduleNextStep()
{
	UGameClockSubsystem* GameClock = Clock.Get();
	if (!GameClock)
	{
		return;
	}
	const float Interval = FMath::Max(5.f, UOrganicGrowthSettings::Get()->StepGameSeconds);
	TWeakObjectPtr<UOrganicGrowthSubsystem> WeakThis(this);
	StepHandle = GameClock->ScheduleNativeIn(Interval, this, [WeakThis]()
	{
		if (UOrganicGrowthSubsystem* Self = WeakThis.Get())
		{
			Self->HandleClockStep();
		}
	});
}

void UOrganicGrowthSubsystem::HandleClockStep()
{
	StepHandle = 0;
	const UOrganicGrowthSettings* Settings = UOrganicGrowthSettings::Get();
	if (Settings->bEnabled)
	{
		const double HourSeconds = HoursToSeconds(1.f);
		if (HourSeconds > 0.0)
		{
			Step(static_cast<float>(FMath::Max(5.f, Settings->StepGameSeconds) / HourSeconds));
		}
	}
	ScheduleNextStep();
}

void UOrganicGrowthSubsystem::HandleClockRebased(double Delta)
{
	// Stored absolute game times follow the clock (scheduled calls are already shifted by it).
	for (TPair<FGameplayTag, FArea>& Pair : Areas)
	{
		if (Pair.Value.ScorchedUntil > 0.0)
		{
			Pair.Value.ScorchedUntil += Delta;
		}
	}
	for (TPair<FName, FCleared>& Pair : Cleared)
	{
		Pair.Value.ClearedAt += Delta;
	}
}

// ---- Simulation -------------------------------------------------------------------------------

int32 UOrganicGrowthSubsystem::CountLivingHearts(const FGameplayTag& Area) const
{
	int32 Count = 0;
	for (const TPair<FName, FHeart>& Pair : Hearts)
	{
		if (!Pair.Value.bDestroyed && Pair.Value.Area == Area)
		{
			++Count;
		}
	}
	return Count;
}

float UOrganicGrowthSubsystem::GetCombinedMultiplier(const FArea& Area) const
{
	float Multiplier = Area.RateMultiplier;
	for (const TPair<FName, float>& Modifier : Area.Modifiers)
	{
		Multiplier *= FMath::Max(0.f, Modifier.Value);
	}
	return Multiplier;
}

float UOrganicGrowthSubsystem::GetSpreadInflowPerHour(const FArea& Area) const
{
	const UOrganicGrowthSettings* Settings = UOrganicGrowthSettings::Get();
	const float Threshold = FMath::Clamp(Settings->SpreadThreshold, 0.f, 0.99f);
	float Inflow = 0.f;
	for (const FGameplayTag& NeighbourTag : Area.Neighbours)
	{
		const FArea* Neighbour = Areas.Find(NeighbourTag);
		if (Neighbour && Neighbour->Level > Threshold)
		{
			Inflow += Settings->SpreadPerHour * (Neighbour->Level - Threshold) / (1.f - Threshold);
		}
	}
	return Inflow;
}

float UOrganicGrowthSubsystem::ComputeDeltaPerHour(const FGameplayTag& Tag, const FArea& Area, double InNow, float* OutInflow) const
{
	const UOrganicGrowthSettings* Settings = UOrganicGrowthSettings::Get();
	const bool bScorched = Area.ScorchedUntil > InNow;
	const bool bHasHeart = CountLivingHearts(Tag) > 0;
	const float Multiplier = GetCombinedMultiplier(Area);
	const float Inflow = bScorched ? 0.f : GetSpreadInflowPerHour(Area);
	if (OutInflow)
	{
		*OutInflow = Inflow;
	}

	float Delta = 0.f;
	if (!bScorched)
	{
		if (bHasHeart)
		{
			Delta += Settings->GrowthPerHour * Multiplier;
		}
		else if (Area.Level >= Settings->SelfSustainLevel && Area.Level > 0.f)
		{
			Delta += Settings->GrowthPerHour * Settings->SelfSustainFactor * Multiplier;
		}
		Delta += Inflow * Multiplier;
	}
	// Nothing feeds it: it withers (also while scorched).
	if (!bHasHeart && Inflow <= 0.f && Area.Level < Settings->SelfSustainLevel)
	{
		Delta -= Settings->WitherPerHour;
	}
	return Delta;
}

void UOrganicGrowthSubsystem::Step(float Hours)
{
	if (Hours <= 0.f || Areas.Num() == 0)
	{
		OnStepped.Broadcast(FMath::Max(0.f, Hours));
		return;
	}

	// Every area reads the levels of the previous step (the order of the map does not matter).
	const double CurrentTime = Now();
	TMap<FGameplayTag, float> NewLevels;
	NewLevels.Reserve(Areas.Num());
	TArray<FGameplayTag> Spread;
	for (const TPair<FGameplayTag, FArea>& Pair : Areas)
	{
		float Inflow = 0.f;
		const float Delta = ComputeDeltaPerHour(Pair.Key, Pair.Value, CurrentTime, &Inflow) * Hours;
		const float NewLevel = FMath::Clamp(Pair.Value.Level + Delta, 0.f, Pair.Value.MaxLevel);
		NewLevels.Add(Pair.Key, NewLevel);
		if (Pair.Value.Level <= 0.f && NewLevel > 0.f && Inflow > 0.f)
		{
			Spread.Add(Pair.Key);
		}
	}

	bool bChanged = false;
	struct FStageChange
	{
		FGameplayTag Area;
		EGrowthStage OldStage;
		EGrowthStage NewStage;
	};
	TArray<FStageChange> StageChanges;
	for (TPair<FGameplayTag, FArea>& Pair : Areas)
	{
		const float NewLevel = NewLevels.FindRef(Pair.Key);
		if (!FMath::IsNearlyEqual(NewLevel, Pair.Value.Level))
		{
			Pair.Value.Level = NewLevel;
			bChanged = true;
		}
		const EGrowthStage OldStage = Pair.Value.Stage;
		UpdateStage(Pair.Key, Pair.Value, false);
		if (Pair.Value.Stage != OldStage)
		{
			StageChanges.Add({ Pair.Key, OldStage, Pair.Value.Stage });
		}
	}
	// Listeners may add areas (a seed, a scorch): tell them once the map is no longer walked.
	for (const FStageChange& Change : StageChanges)
	{
		PublishStageChange(Change.Area, Change.OldStage, Change.NewStage);
	}
	for (const FGameplayTag& Area : Spread)
	{
		Publish(OrganicGrowthTags::Event_Growth_Spread, Area, NewLevels.FindRef(Area));
	}

	OnStepped.Broadcast(Hours);
	if (bChanged)
	{
		OnGrowthChanged.Broadcast();
	}
}

void UOrganicGrowthSubsystem::Simulate(float GameHours)
{
	if (GameHours <= 0.f)
	{
		return;
	}
	// Same granularity as the clock steps, so spreading behaves the same.
	const double HourSeconds = HoursToSeconds(1.f);
	const float StepHours = HourSeconds > 0.0
		? static_cast<float>(FMath::Max(5.f, UOrganicGrowthSettings::Get()->StepGameSeconds) / HourSeconds)
		: 1.f / 60.f;
	float Left = GameHours;
	int32 Guard = 100000;
	while (Left > KINDA_SMALL_NUMBER && Guard-- > 0)
	{
		const float Hours = FMath::Min(Left, StepHours);
		Step(Hours);
		Left -= Hours;
	}
}

void UOrganicGrowthSubsystem::UpdateStage(const FGameplayTag& Tag, FArea& Area, bool bPublish)
{
	const EGrowthStage NewStage = LevelToStage(Area.Level);
	if (NewStage == Area.Stage)
	{
		return;
	}
	const EGrowthStage OldStage = Area.Stage;
	Area.Stage = NewStage;
	if (bPublish)
	{
		PublishStageChange(Tag, OldStage, NewStage);
	}
}

void UOrganicGrowthSubsystem::PublishStageChange(const FGameplayTag& Tag, EGrowthStage OldStage, EGrowthStage NewStage)
{
	UE_LOG(LogOrganicGrowth, Log, TEXT("%s: %s -> %s (level %.2f)"), *Tag.ToString(),
		*UEnum::GetValueAsString(OldStage), *UEnum::GetValueAsString(NewStage), GetLevel(Tag));
	OnStageChanged.Broadcast(Tag, NewStage, OldStage);
	Publish(OrganicGrowthTags::Event_Growth_StageChanged, Tag, static_cast<float>(static_cast<uint8>(NewStage)));
}

// ---- Reading ----------------------------------------------------------------------------------

float UOrganicGrowthSubsystem::GetLevel(FGameplayTag Zone) const
{
	const FArea* Area = FindAreaOrParent(Zone);
	return Area ? Area->Level : 0.f;
}

EGrowthStage UOrganicGrowthSubsystem::GetStage(FGameplayTag Zone) const
{
	const FArea* Area = FindAreaOrParent(Zone);
	return Area ? Area->Stage : EGrowthStage::None;
}

float UOrganicGrowthSubsystem::GetHighestLevelWithin(FGameplayTag Zone) const
{
	float Highest = GetLevel(Zone);
	for (const TPair<FGameplayTag, FArea>& Pair : Areas)
	{
		if (Pair.Key.MatchesTag(Zone))
		{
			Highest = FMath::Max(Highest, Pair.Value.Level);
		}
	}
	return Highest;
}

float UOrganicGrowthSubsystem::GetStageThreshold(EGrowthStage Stage)
{
	return UOrganicGrowthSettings::Get()->Stages.GetThreshold(Stage);
}

EGrowthStage UOrganicGrowthSubsystem::LevelToStage(float Level)
{
	return UOrganicGrowthSettings::Get()->Stages.GetStage(Level);
}

FGameplayTag UOrganicGrowthSubsystem::StageToTag(EGrowthStage Stage)
{
	switch (Stage)
	{
	case EGrowthStage::Spores:    return OrganicGrowthTags::Growth_Stage_Spores;
	case EGrowthStage::Creeping:  return OrganicGrowthTags::Growth_Stage_Creeping;
	case EGrowthStage::Overgrown: return OrganicGrowthTags::Growth_Stage_Overgrown;
	case EGrowthStage::Consumed:  return OrganicGrowthTags::Growth_Stage_Consumed;
	default:                      return OrganicGrowthTags::Growth_Stage_None;
	}
}

bool UOrganicGrowthSubsystem::GetAreaState(FGameplayTag Area, FGrowthAreaState& OutState) const
{
	const FArea* Found = Areas.Find(Area);
	if (!Found)
	{
		return false;
	}
	const double CurrentTime = Now();
	OutState.Area = Area;
	OutState.Level = Found->Level;
	OutState.Stage = Found->Stage;
	OutState.LivingHearts = CountLivingHearts(Area);
	OutState.ScorchedSecondsLeft = FMath::Max(0.0, Found->ScorchedUntil - CurrentTime);
	OutState.LevelPerHour = ComputeDeltaPerHour(Area, *Found, CurrentTime);
	OutState.Neighbours = Found->Neighbours;
	return true;
}

TArray<FGrowthAreaState> UOrganicGrowthSubsystem::GetAreaStates() const
{
	TArray<FGrowthAreaState> States;
	States.Reserve(Areas.Num());
	for (const TPair<FGameplayTag, FArea>& Pair : Areas)
	{
		FGrowthAreaState State;
		GetAreaState(Pair.Key, State);
		States.Add(State);
	}
	States.Sort([](const FGrowthAreaState& A, const FGrowthAreaState& B) { return A.Level > B.Level; });
	return States;
}

// ---- Changing ---------------------------------------------------------------------------------

void UOrganicGrowthSubsystem::SetLevel(FGameplayTag Area, float NewLevel)
{
	if (!Area.IsValid())
	{
		return;
	}
	FArea& Found = FindOrAddArea(Area);
	Found.Level = FMath::Clamp(NewLevel, 0.f, Found.MaxLevel);
	UpdateStage(Area, Found, true);
	OnGrowthChanged.Broadcast();
}

void UOrganicGrowthSubsystem::Seed(FGameplayTag Area, float Amount)
{
	if (!Area.IsValid() || Amount <= 0.f)
	{
		return;
	}
	SetLevel(Area, FindOrAddArea(Area).Level + Amount);
}

void UOrganicGrowthSubsystem::Scorch(FGameplayTag Area, float Amount, float Hours, AActor* Instigator)
{
	if (Area.IsValid())
	{
		const float Removed = CutBack(Area, Amount, Hours);
		Publish(OrganicGrowthTags::Event_Growth_Scorched, Area, Removed, Instigator);
		OnGrowthChanged.Broadcast();
	}
}

void UOrganicGrowthSubsystem::Weed(FGameplayTag Area, float Amount, float Hours)
{
	if (Area.IsValid())
	{
		CutBack(Area, Amount, Hours);
		OnGrowthChanged.Broadcast();
	}
}

float UOrganicGrowthSubsystem::CutBack(const FGameplayTag& Area, float Amount, float Hours)
{
	FArea& Found = FindOrAddArea(Area);
	const float Before = Found.Level;
	const float Duration = Hours < 0.f ? UOrganicGrowthSettings::Get()->ScorchHours : Hours;
	Found.ScorchedUntil = FMath::Max(Found.ScorchedUntil, Now() + HoursToSeconds(Duration));
	Found.Level = FMath::Clamp(Found.Level - FMath::Max(0.f, Amount), 0.f, Found.MaxLevel);
	const float Removed = Before - Found.Level;
	UpdateStage(Area, Found, true); // listeners may add areas: Found is not used after this
	return Removed;
}

void UOrganicGrowthSubsystem::SetRateModifier(FGameplayTag Area, FName Source, float Multiplier)
{
	if (Area.IsValid())
	{
		FindOrAddArea(Area).Modifiers.Add(Source, FMath::Max(0.f, Multiplier));
	}
}

void UOrganicGrowthSubsystem::ClearRateModifier(FGameplayTag Area, FName Source)
{
	if (FArea* Found = Areas.Find(Area))
	{
		Found->Modifiers.Remove(Source);
	}
}

void UOrganicGrowthSubsystem::ClearRateModifiersFromSource(FName Source)
{
	for (TPair<FGameplayTag, FArea>& Pair : Areas)
	{
		Pair.Value.Modifiers.Remove(Source);
	}
}

// ---- Hearts -----------------------------------------------------------------------------------

bool UOrganicGrowthSubsystem::RegisterHeart(FName HeartId, FGameplayTag Area)
{
	if (HeartId.IsNone())
	{
		return false;
	}
	if (FHeart* Existing = Hearts.Find(HeartId))
	{
		if (Area.IsValid() && Existing->Area != Area)
		{
			// The placed actor is the truth for its area (settings may be out of date).
			Existing->Area = Area;
			FindOrAddArea(Area);
		}
		return !Existing->bDestroyed;
	}
	if (!Area.IsValid())
	{
		UE_LOG(LogOrganicGrowth, Warning, TEXT("Heart %s has no area: it will not make anything grow."), *HeartId.ToString());
	}
	else
	{
		FindOrAddArea(Area);
	}
	Hearts.Add(HeartId, FHeart{ Area, false });
	OnHeartChanged.Broadcast(HeartId, true);
	return true;
}

bool UOrganicGrowthSubsystem::DestroyHeart(FName HeartId, AActor* Instigator)
{
	FHeart* Heart = Hearts.Find(HeartId);
	if (!Heart || Heart->bDestroyed)
	{
		return false;
	}
	Heart->bDestroyed = true;
	const FGameplayTag Area = Heart->Area;
	if (FArea* Found = Areas.Find(Area))
	{
		Found->Level = FMath::Max(0.f, Found->Level - UOrganicGrowthSettings::Get()->HeartDeathLevelDrop);
		UpdateStage(Area, *Found, true);
	}
	OnHeartChanged.Broadcast(HeartId, false);
	OnGrowthChanged.Broadcast();
	return true;
}

bool UOrganicGrowthSubsystem::IsHeartAlive(FName HeartId) const
{
	const FHeart* Heart = Hearts.Find(HeartId);
	return Heart && !Heart->bDestroyed;
}

TArray<FName> UOrganicGrowthSubsystem::GetLivingHearts(FGameplayTag Zone) const
{
	TArray<FName> Result;
	for (const TPair<FName, FHeart>& Pair : Hearts)
	{
		if (!Pair.Value.bDestroyed && (!Zone.IsValid() || Pair.Value.Area.MatchesTag(Zone)))
		{
			Result.Add(Pair.Key);
		}
	}
	return Result;
}

// ---- Cleared objects and breaches ---------------------------------------------------------------

void UOrganicGrowthSubsystem::NotifyCleared(FName ObjectId, float RegrowHours)
{
	if (!ObjectId.IsNone())
	{
		Cleared.Add(ObjectId, FCleared{ Now(), HoursToSeconds(FMath::Max(0.f, RegrowHours)) });
	}
}

bool UOrganicGrowthSubsystem::IsCleared(FName ObjectId, double& OutSecondsLeft) const
{
	OutSecondsLeft = 0.0;
	const FCleared* Found = Cleared.Find(ObjectId);
	if (!Found)
	{
		return false;
	}
	OutSecondsLeft = FMath::Max(0.0, Found->ClearedAt + Found->RegrowAfterSeconds - Now());
	return true;
}

void UOrganicGrowthSubsystem::ForgetCleared(FName ObjectId)
{
	Cleared.Remove(ObjectId);
}

bool UOrganicGrowthSubsystem::MarkBreachOpened(FName BreachId)
{
	if (BreachId.IsNone() || OpenedBreaches.Contains(BreachId))
	{
		return false;
	}
	OpenedBreaches.Add(BreachId);
	return true;
}

// ---- Events -----------------------------------------------------------------------------------

void UOrganicGrowthSubsystem::Publish(const FGameplayTag& EventTag, const FGameplayTag& Area, float Magnitude, AActor* Instigator) const
{
	UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	FEventContext Context;
	Context.EventTag = EventTag;
	Context.Instigator = Instigator;
	Context.Sender = Instigator;
	Context.Magnitude = Magnitude;
	Context.Name = Area.GetTagName();
	Context.AdditionalTags.AddTag(Area);
	Context.AdditionalTags.AddTag(StageToTag(GetStage(Area)));
	Bus->Broadcast(EventTag, Context);
}

// ---- Save -------------------------------------------------------------------------------------

FInstancedStruct UOrganicGrowthSubsystem::CaptureState_Implementation() const
{
	const double CurrentTime = Now();
	FGrowthSaveData Data;
	for (const TPair<FGameplayTag, FArea>& Pair : Areas)
	{
		FGrowthAreaSaveRecord& Record = Data.Areas.AddDefaulted_GetRef();
		Record.Area = Pair.Key;
		Record.Level = Pair.Value.Level;
		Record.ScorchedSecondsLeft = FMath::Max(0.0, Pair.Value.ScorchedUntil - CurrentTime);
	}
	for (const TPair<FName, FHeart>& Pair : Hearts)
	{
		FGrowthHeartSaveRecord& Record = Data.Hearts.AddDefaulted_GetRef();
		Record.HeartId = Pair.Key;
		Record.Area = Pair.Value.Area;
		Record.bDestroyed = Pair.Value.bDestroyed;
	}
	for (const TPair<FName, FCleared>& Pair : Cleared)
	{
		FGrowthClearedSaveRecord& Record = Data.Cleared.AddDefaulted_GetRef();
		Record.ObjectId = Pair.Key;
		Record.AgeSeconds = FMath::Max(0.0, CurrentTime - Pair.Value.ClearedAt);
		Record.RegrowAfterSeconds = Pair.Value.RegrowAfterSeconds;
	}
	Data.OpenedBreaches = OpenedBreaches.Array();
	return FInstancedStruct::Make(Data);
}

void UOrganicGrowthSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FGrowthSaveData* Data = InState.GetPtr<FGrowthSaveData>();
	if (!Data)
	{
		return;
	}
	// Links and multipliers given at run time by other systems are not part of the save: keep them.
	TMap<FGameplayTag, FGameplayTagContainer> RuntimeNeighbours;
	TMap<FGameplayTag, TMap<FName, float>> RuntimeModifiers;
	for (const TPair<FGameplayTag, FArea>& Pair : Areas)
	{
		RuntimeNeighbours.Add(Pair.Key, Pair.Value.Neighbours);
		RuntimeModifiers.Add(Pair.Key, Pair.Value.Modifiers);
	}

	// Start from the settings (links, speeds, hearts of the design), then lay the save over them.
	BuildFromSettings();
	for (const TPair<FGameplayTag, FGameplayTagContainer>& Pair : RuntimeNeighbours)
	{
		FArea& Area = FindOrAddArea(Pair.Key);
		Area.Neighbours.AppendTags(Pair.Value);
		Area.Modifiers = RuntimeModifiers.FindRef(Pair.Key);
	}
	const double CurrentTime = Now();
	for (const FGrowthAreaSaveRecord& Record : Data->Areas)
	{
		if (!Record.Area.IsValid())
		{
			continue;
		}
		FArea& Area = FindOrAddArea(Record.Area);
		Area.Level = FMath::Clamp(Record.Level, 0.f, Area.MaxLevel);
		Area.ScorchedUntil = Record.ScorchedSecondsLeft > 0.0 ? CurrentTime + Record.ScorchedSecondsLeft : 0.0;
		Area.Stage = EGrowthStage::None;
		UpdateStage(Record.Area, Area, false);
	}
	for (const FGrowthHeartSaveRecord& Record : Data->Hearts)
	{
		if (!Record.HeartId.IsNone())
		{
			Hearts.Add(Record.HeartId, FHeart{ Record.Area, Record.bDestroyed });
		}
	}
	for (const FGrowthClearedSaveRecord& Record : Data->Cleared)
	{
		if (!Record.ObjectId.IsNone())
		{
			Cleared.Add(Record.ObjectId, FCleared{ CurrentTime - Record.AgeSeconds, Record.RegrowAfterSeconds });
		}
	}
	OpenedBreaches.Append(Data->OpenedBreaches);

	OnGrowthRestored.Broadcast();
	OnGrowthChanged.Broadcast();
}
