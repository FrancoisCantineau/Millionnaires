#include "ProvisionsSubsystem.h"

#include "ProvisionsSettings.h"
#include "ProvisionsTags.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Event/GameplayEventBus.h"
#include "Time/GameClockSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "StructUtils/InstancedStruct.h"

DEFINE_LOG_CATEGORY(LogProvisions);

UProvisionsSubsystem* UProvisionsSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UProvisionsSubsystem>() : nullptr;
}

void UProvisionsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Collection.InitializeDependency<UGameplayEventBus>();
	Clock = Collection.InitializeDependency<UGameClockSubsystem>();
	Super::Initialize(Collection);

	ScheduleNextStep();
	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("Provisions"), this);
	}
}

void UProvisionsSubsystem::Deinitialize()
{
	if (UGameClockSubsystem* GameClock = Clock.Get())
	{
		GameClock->CancelScheduled(StepHandle);
	}
	StepHandle = 0;
	Clock.Reset();
	Super::Deinitialize();
}

void UProvisionsSubsystem::ScheduleNextStep()
{
	UGameClockSubsystem* GameClock = Clock.Get();
	if (!GameClock)
	{
		return;
	}
	const float Hours = FMath::Max(0.1f, UProvisionsSettings::Get()->SpoilStepHours);
	TWeakObjectPtr<UProvisionsSubsystem> WeakThis(this);
	StepHandle = GameClock->ScheduleNativeIn(GameClock->HoursToGameSeconds(Hours), this, [WeakThis, Hours]()
	{
		if (UProvisionsSubsystem* Self = WeakThis.Get())
		{
			Self->OnSpoilStep.Broadcast(Hours / 24.f);
			Self->ScheduleNextStep();
		}
	});
}

// ---- Rations ------------------------------------------------------------------------------------

float UProvisionsSubsystem::GetPortion(ERationLevel Level)
{
	switch (Level)
	{
	case ERationLevel::Reduced: return UProvisionsSettings::Get()->ReducedPortion;
	case ERationLevel::Minimal: return UProvisionsSettings::Get()->MinimalPortion;
	default: return 1.f;
	}
}

void UProvisionsSubsystem::SetRations(ERationLevel NewLevel)
{
	if (NewLevel == Rations)
	{
		return;
	}
	Rations = NewLevel;
	OnRationsChanged.Broadcast(NewLevel);
	Publish(ProvisionsTags::Event_Provisions_RationsChanged, FGameplayTag(), GetPortion(NewLevel));
}

// ---- Hunger -------------------------------------------------------------------------------------

ECrewHungerStage UProvisionsSubsystem::GetCrewHungerStage() const
{
	const UProvisionsSettings* Settings = UProvisionsSettings::Get();
	return CrewHunger01 >= Settings->StarvingFrom ? ECrewHungerStage::Starving
		: (CrewHunger01 >= Settings->HungryFrom ? ECrewHungerStage::Hungry : ECrewHungerStage::Fed);
}

void UProvisionsSubsystem::ReportDay(float Eaten01)
{
	const UProvisionsSettings* Settings = UProvisionsSettings::Get();
	const float Eaten = FMath::Clamp(Eaten01, 0.f, 1.f);
	SetCrewHunger(Eaten >= Settings->EnoughPortion ? CrewHunger01 - Settings->ReliefPerFullDay
		: CrewHunger01 + (1.f - Eaten) * Settings->HungerPerEmptyDay);
}

void UProvisionsSubsystem::SetCrewHunger(float NewHunger01)
{
	const ECrewHungerStage OldStage = GetCrewHungerStage();
	const float Clamped = FMath::Clamp(NewHunger01, 0.f, 1.f);
	if (FMath::IsNearlyEqual(Clamped, CrewHunger01))
	{
		return;
	}
	CrewHunger01 = Clamped;
	const ECrewHungerStage Stage = GetCrewHungerStage();
	OnCrewHungerChanged.Broadcast(Clamped, Stage);
	if (Stage == OldStage)
	{
		return;
	}
	UE_LOG(LogProvisions, Log, TEXT("Crew hunger %.2f (%s)"), Clamped, *UEnum::GetValueAsString(Stage));
	if (Stage == ECrewHungerStage::Fed)
	{
		Publish(ProvisionsTags::Event_Provisions_CrewFed, FGameplayTag(), Clamped);
	}
	else if (Stage > OldStage)
	{
		Publish(Stage == ECrewHungerStage::Starving ? ProvisionsTags::Event_Provisions_CrewStarving : ProvisionsTags::Event_Provisions_CrewHungry, FGameplayTag(), Clamped);
	}
}

// ---- Spoiling -----------------------------------------------------------------------------------

float UProvisionsSubsystem::GetSpoiled(const FGameplayTag& Resource, float Amount, bool bCold, float Days, FGameplayTag& OutBecomes, float& OutUnits) const
{
	OutBecomes = FGameplayTag();
	OutUnits = 0.f;
	const FProvisionSpoilRule* Best = nullptr;
	for (const FProvisionSpoilRule& Rule : UProvisionsSettings::Get()->SpoilRules)
	{
		if (Rule.Resource.IsValid() && Resource.MatchesTag(Rule.Resource) && (!Best || Rule.Resource.MatchesTag(Best->Resource)))
		{
			Best = &Rule;
		}
	}
	const float PerDay = Best ? FMath::Clamp(bCold ? Best->LossPerDayCold : Best->LossPerDayWarm, 0.f, 1.f) : 0.f;
	if (PerDay <= 0.f || Amount <= 0.f || Days <= 0.f)
	{
		return 0.f;
	}
	const float Lost = Amount * (1.f - FMath::Pow(1.f - PerDay, Days));
	OutBecomes = Best->Becomes;
	OutUnits = Best->Becomes.IsValid() ? Lost * Best->BecomesRatio : 0.f;
	return Lost;
}

FGameplayTagContainer UProvisionsSubsystem::GetColdZones() const
{
	return UProvisionsSettings::Get()->ColdZones;
}

bool UProvisionsSubsystem::IsIgnored(FGameplayTag Zone) const
{
	return Zone.IsValid() && Zone.MatchesAny(UProvisionsSettings::Get()->IgnoredZones);
}

bool UProvisionsSubsystem::IsCold(FGameplayTag Zone) const
{
	for (const FGameplayTag& ColdZone : UProvisionsSettings::Get()->ColdZones)
	{
		if (Zone.MatchesTag(ColdZone))
		{
			const TSet<FName>* Cuts = ColdCuts.Find(ColdZone);
			return !Cuts || Cuts->Num() == 0;
		}
	}
	return false;
}

void UProvisionsSubsystem::SetColdPower(FGameplayTag Zone, FName Source, bool bOn, bool bAnnounce)
{
	if (!Zone.IsValid() || !UProvisionsSettings::Get()->ColdZones.HasTagExact(Zone))
	{
		return;
	}
	const bool bWasCold = IsCold(Zone);
	TSet<FName>& Cuts = ColdCuts.FindOrAdd(Zone);
	if (bOn)
	{
		Cuts.Remove(Source);
	}
	else
	{
		Cuts.Add(Source);
	}
	if (bAnnounce && bWasCold && !IsCold(Zone))
	{
		Publish(ProvisionsTags::Event_Provisions_ColdLost, Zone, 0.f);
	}
}

void UProvisionsSubsystem::ReportSpoiled(const FGameplayTag& Resource, float Units)
{
	if (!Resource.IsValid() || Units <= 0.f)
	{
		return;
	}
	float& Waiting = SpoiledSinceNews.FindOrAdd(Resource);
	Waiting += Units;
	if (Waiting >= 1.f)
	{
		const float Told = Waiting;
		Waiting = 0.f;
		Publish(ProvisionsTags::Event_Provisions_Spoiled, Resource, Told);
	}
}

// ---- Dashboards ---------------------------------------------------------------------------------

float UProvisionsSubsystem::GetStock(FGameplayTag Resource) const
{
	return StockQuery.IsBound() ? StockQuery.Execute(Resource) : -1.f;
}

float UProvisionsSubsystem::GetDaysLeft() const
{
	return DaysLeftQuery.IsBound() ? DaysLeftQuery.Execute() : -1.f;
}

void UProvisionsSubsystem::Publish(const FGameplayTag& EventTag, const FGameplayTag& Detail, float Magnitude) const
{
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		Bus->PublishEventWithDetails(EventTag, nullptr, Detail.IsValid() ? FGameplayTagContainer(Detail) : FGameplayTagContainer(), Magnitude);
	}
}

// ---- Save ---------------------------------------------------------------------------------------

FInstancedStruct UProvisionsSubsystem::CaptureState_Implementation() const
{
	FProvisionsSaveData Data;
	Data.Rations = Rations;
	Data.CrewHunger01 = CrewHunger01;
	return FInstancedStruct::Make(Data);
}

void UProvisionsSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FProvisionsSaveData* Data = InState.GetPtr<FProvisionsSaveData>())
	{
		Rations = Data->Rations;
		CrewHunger01 = FMath::Clamp(Data->CrewHunger01, 0.f, 1.f);
		SpoiledSinceNews.Reset();
		OnRestored.Broadcast();
	}
}

// ---- Console ------------------------------------------------------------------------------------

namespace ProvisionsDebug
{
	static void Status(const UProvisionsSubsystem& Food)
	{
		const FString Text = FString::Printf(TEXT("rations %s (%.0f %%)  crew hunger %.2f %s  days left %.1f"), *UEnum::GetValueAsString(Food.GetRations()),
			UProvisionsSubsystem::GetPortion(Food.GetRations()) * 100.f, Food.GetCrewHunger01(), *UEnum::GetValueAsString(Food.GetCrewHungerStage()), Food.GetDaysLeft());
		UE_LOG(LogProvisions, Display, TEXT("%s"), *Text);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(INDEX_NONE, 8.f, FColor::Green, Text);
		}
	}
}

static FAutoConsoleCommandWithWorldAndArgs GFoodStatusCmd(
	TEXT("food.status"), TEXT("food.status: rations, hunger of the crew, days left."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (const UProvisionsSubsystem* Food = UProvisionsSubsystem::Get(World))
		{
			ProvisionsDebug::Status(*Food);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GFoodRationsCmd(
	TEXT("food.rations"), TEXT("food.rations <0 full, 1 reduced, 2 minimal>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UProvisionsSubsystem* Food = UProvisionsSubsystem::Get(World))
		{
			Food->SetRations(static_cast<ERationLevel>(Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 0, 2) : 0));
			ProvisionsDebug::Status(*Food);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GFoodHungerCmd(
	TEXT("food.hunger"), TEXT("food.hunger <0..1>: hunger of the crew."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UProvisionsSubsystem* Food = UProvisionsSubsystem::Get(World))
		{
			Food->SetCrewHunger(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.f);
			ProvisionsDebug::Status(*Food);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GFoodSpoilCmd(
	TEXT("food.spoil"), TEXT("food.spoil <days>: stored food ages that much at once."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UProvisionsSubsystem* Food = UProvisionsSubsystem::Get(World))
		{
			Food->OnSpoilStep.Broadcast(Args.Num() > 0 ? FMath::Clamp(FCString::Atof(*Args[0]), 0.f, 100.f) : 1.f);
			ProvisionsDebug::Status(*Food);
		}
	}));
