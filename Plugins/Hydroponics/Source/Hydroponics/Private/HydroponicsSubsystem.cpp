#include "HydroponicsSubsystem.h"

#include "HydroponicsSettings.h"
#include "HydroponicsTags.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Event/GameplayEventBus.h"
#include "Text/GameTextSettings.h"
#include "Time/GameClockSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "StructUtils/InstancedStruct.h"

DEFINE_LOG_CATEGORY(LogHydroponics);

namespace HydroponicsPrivate
{
	constexpr float MinUnits = 0.05f;

	static const FHydroCrop* FindCrop(FName CropId)
	{
		return UHydroponicsSettings::Get()->Crops.FindByPredicate([CropId](const FHydroCrop& Crop) { return Crop.Id == CropId; });
	}
}

float UHydroponicsSubsystem::FConditions::GetInfestation() const
{
	float Highest = 0.f;
	for (const TPair<FName, float>& Pair : Infestations)
	{
		Highest = FMath::Max(Highest, Pair.Value);
	}
	return Highest;
}

UHydroponicsSubsystem* UHydroponicsSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UHydroponicsSubsystem>() : nullptr;
}

void UHydroponicsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Collection.InitializeDependency<UGameplayEventBus>();
	Clock = Collection.InitializeDependency<UGameClockSubsystem>();
	Super::Initialize(Collection);

	BuildFromSettings();
	ScheduleNextStep();
	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("Hydroponics"), this);
	}
}

void UHydroponicsSubsystem::Deinitialize()
{
	if (UGameClockSubsystem* GameClock = Clock.Get())
	{
		GameClock->CancelScheduled(StepHandle);
	}
	StepHandle = 0;
	Clock.Reset();
	Super::Deinitialize();
}

void UHydroponicsSubsystem::BuildFromSettings()
{
	const UHydroponicsSettings* Settings = UHydroponicsSettings::Get();
	Farms.Reset();
	for (const FHydroFarmConfig& Config : Settings->Farms)
	{
		if (!Config.Zone.IsValid() || Farms.ContainsByPredicate([&Config](const FHydroFarm& F) { return F.Zone == Config.Zone; }))
		{
			continue;
		}
		FHydroFarm& Farm = Farms.AddDefaulted_GetRef();
		Farm.Zone = Config.Zone;
		Farm.bRunning = Config.bRunningAtStart;
		Farm.NextCrop = !Config.StartCrop.IsNone() ? Config.StartCrop : (Settings->Crops.Num() > 0 ? Settings->Crops[0].Id : NAME_None);
		Farm.Water01 = FMath::Clamp(Config.StartWater01, 0.f, 1.f);
		Farm.Nutrients01 = FMath::Clamp(Config.StartNutrients01, 0.f, 1.f);
		Farm.Beds.SetNum(FMath::Max(1, Config.Beds));
		if (Farm.bRunning)
		{
			for (FHydroBed& Bed : Farm.Beds)
			{
				Plant(Farm, Bed, true);
			}
		}
	}
}

FHydroFarm* UHydroponicsSubsystem::FindFarm(const FGameplayTag& Zone)
{
	return const_cast<FHydroFarm*>(static_cast<const UHydroponicsSubsystem*>(this)->FindFarm(Zone));
}

const FHydroFarm* UHydroponicsSubsystem::FindFarm(const FGameplayTag& Zone) const
{
	for (FGameplayTag Current = Zone; Current.IsValid(); Current = Current.RequestDirectParent())
	{
		if (const FHydroFarm* Farm = Farms.FindByPredicate([&Current](const FHydroFarm& F) { return F.Zone == Current; }))
		{
			return Farm;
		}
	}
	return nullptr;
}

const UHydroponicsSubsystem::FConditions& UHydroponicsSubsystem::GetConditions(const FGameplayTag& FarmZone) const
{
	static const FConditions Fine;
	const FConditions* Found = Conditions.Find(FarmZone);
	return Found ? *Found : Fine;
}

// ---- Reading ------------------------------------------------------------------------------------

TArray<FGameplayTag> UHydroponicsSubsystem::GetFarmZones() const
{
	TArray<FGameplayTag> Zones;
	for (const FHydroFarm& Farm : Farms)
	{
		Zones.Add(Farm.Zone);
	}
	return Zones;
}

bool UHydroponicsSubsystem::GetFarm(FGameplayTag Zone, FHydroFarm& OutFarm) const
{
	const FHydroFarm* Farm = FindFarm(Zone);
	if (Farm)
	{
		OutFarm = *Farm;
	}
	return Farm != nullptr;
}

bool UHydroponicsSubsystem::GetBed(FGameplayTag Zone, int32 BedIndex, FHydroBed& OutBed) const
{
	const FHydroFarm* Farm = FindFarm(Zone);
	if (!Farm || !Farm->Beds.IsValidIndex(BedIndex))
	{
		return false;
	}
	OutBed = Farm->Beds[BedIndex];
	return true;
}

bool UHydroponicsSubsystem::GetCrop(FName CropId, FHydroCrop& OutCrop)
{
	const FHydroCrop* Crop = HydroponicsPrivate::FindCrop(CropId);
	if (Crop)
	{
		OutCrop = *Crop;
	}
	return Crop != nullptr;
}

FText UHydroponicsSubsystem::GetCropName(FName CropId)
{
	const FHydroCrop* Crop = HydroponicsPrivate::FindCrop(CropId);
	const FText Default = Crop && !Crop->DisplayName.IsEmpty() ? Crop->DisplayName : FText::FromName(CropId);
	return GameText::Get(FName(*(TEXT("Hydroponics.Crop.") + CropId.ToString())), Default);
}

bool UHydroponicsSubsystem::GetReport(FGameplayTag Zone, FHydroFarmReport& OutReport) const
{
	const FHydroFarm* Farm = FindFarm(Zone);
	if (!Farm)
	{
		return false;
	}
	const FConditions& Around = GetConditions(Farm->Zone);
	OutReport = FHydroFarmReport();
	OutReport.Zone = Farm->Zone;
	OutReport.bRunning = Farm->bRunning;
	OutReport.bPowered = Around.PowerCuts.Num() == 0;
	OutReport.bWaterSupply = Around.WaterCuts.Num() == 0;
	OutReport.Water01 = Farm->Water01;
	OutReport.Nutrients01 = Farm->Nutrients01;
	OutReport.Infestation01 = Around.GetInfestation();
	OutReport.Beds = Farm->Beds.Num();
	OutReport.Speed01 = GetSpeed(*Farm);
	for (const FHydroBed& Bed : Farm->Beds)
	{
		switch (Bed.State)
		{
		case EHydroBedState::Growing:
		{
			++OutReport.Growing;
			const FHydroCrop* Crop = HydroponicsPrivate::FindCrop(Bed.Crop);
			if (Crop && OutReport.Speed01 > KINDA_SMALL_NUMBER)
			{
				const float Hours = (1.f - Bed.Growth01) * Crop->GrowHours / OutReport.Speed01;
				OutReport.HoursToRipe = OutReport.HoursToRipe < 0.f ? Hours : FMath::Min(OutReport.HoursToRipe, Hours);
			}
			break;
		}
		case EHydroBedState::Ripe:
			++OutReport.Ripe;
			OutReport.RipeUnits += Bed.Units;
			break;
		case EHydroBedState::Dead:
			++OutReport.Dead;
			break;
		default:
			break;
		}
	}
	return true;
}

float UHydroponicsSubsystem::GetRipeUnits(FGameplayTag Zone, FGameplayTag Produce) const
{
	float Total = 0.f;
	if (const FHydroFarm* Farm = FindFarm(Zone))
	{
		for (const FHydroBed& Bed : Farm->Beds)
		{
			const FHydroCrop* Crop = Bed.State == EHydroBedState::Ripe ? HydroponicsPrivate::FindCrop(Bed.Crop) : nullptr;
			Total += Crop && Crop->Produce == Produce ? Bed.Units : 0.f;
		}
	}
	return Total;
}

bool UHydroponicsSubsystem::HasTrouble(FGameplayTag Zone, EHydroTrouble Trouble) const
{
	const FHydroFarm* Farm = FindFarm(Zone);
	return Farm && IsTroubled(*Farm, Trouble);
}

bool UHydroponicsSubsystem::IsTroubled(const FHydroFarm& Farm, EHydroTrouble Trouble) const
{
	if (!Farm.bRunning)
	{
		return false;
	}
	const UHydroponicsSettings* Settings = UHydroponicsSettings::Get();
	const FConditions& Around = GetConditions(Farm.Zone);
	switch (Trouble)
	{
	case EHydroTrouble::Light: return Around.PowerCuts.Num() > 0;
	case EHydroTrouble::Nutrients: return Farm.Nutrients01 < Settings->TroubleBelow01;
	case EHydroTrouble::Infestation: return Around.GetInfestation() >= Settings->SickFromInfestation;
	// Low because the pumps have not filled it yet is no trouble.
	case EHydroTrouble::Water: return Farm.Water01 < Settings->TroubleBelow01 && (Around.WaterCuts.Num() > 0 || Around.PowerCuts.Num() > 0);
	default: return false;
	}
}

// ---- Working on it --------------------------------------------------------------------------------

void UHydroponicsSubsystem::Plant(FHydroFarm& Farm, FHydroBed& Bed, bool bSpread) const
{
	const int32 Index = static_cast<int32>(&Bed - Farm.Beds.GetData());
	Bed = FHydroBed();
	if (HydroponicsPrivate::FindCrop(Farm.NextCrop))
	{
		Bed.Crop = Farm.NextCrop;
		Bed.State = EHydroBedState::Growing;
		Bed.Growth01 = bSpread && Farm.Beds.Num() > 1 ? UHydroponicsSettings::Get()->PlantingSpread01 * Index / (Farm.Beds.Num() - 1) : 0.f;
	}
}

bool UHydroponicsSubsystem::CanStart(FGameplayTag Zone) const
{
	const FHydroFarm* Farm = FindFarm(Zone);
	return Farm && !Farm->bRunning && GetConditions(Farm->Zone).PowerCuts.Num() == 0;
}

bool UHydroponicsSubsystem::StartFarm(FGameplayTag Zone, AActor* Instigator)
{
	FHydroFarm* Farm = FindFarm(Zone);
	if (!Farm || !CanStart(Zone))
	{
		return false;
	}
	Farm->bRunning = true;
	for (FHydroBed& Bed : Farm->Beds)
	{
		if (Bed.State == EHydroBedState::Empty)
		{
			Plant(*Farm, Bed, true);
		}
	}
	const FGameplayTag FarmZone = Farm->Zone;
	UE_LOG(LogHydroponics, Log, TEXT("%s restarted"), *FarmZone.ToString());
	Publish(HydroponicsTags::Event_Hydroponics_Started, FarmZone, NAME_None, 0.f, Instigator);
	RefreshTroubles(*Farm, true);
	OnFarmChanged.Broadcast(FarmZone);
	return true;
}

bool UHydroponicsSubsystem::SetNextCrop(FGameplayTag Zone, FName CropId)
{
	FHydroFarm* Farm = FindFarm(Zone);
	if (!Farm || !HydroponicsPrivate::FindCrop(CropId))
	{
		return false;
	}
	Farm->NextCrop = CropId;
	OnFarmChanged.Broadcast(FGameplayTag(Farm->Zone));
	return true;
}

int32 UHydroponicsSubsystem::Harvest(FGameplayTag Zone, int32 BedIndex, AActor* Harvester)
{
	FHydroFarm* Farm = FindFarm(Zone);
	if (!Farm || !Farm->Beds.IsValidIndex(BedIndex) || Farm->Beds[BedIndex].State != EHydroBedState::Ripe)
	{
		return 0;
	}
	FHydroBed& Bed = Farm->Beds[BedIndex];
	const FHydroCrop* Crop = HydroponicsPrivate::FindCrop(Bed.Crop);
	const FGameplayTag Produce = Crop ? Crop->Produce : FGameplayTag();
	const FGameplayTag FarmZone = Farm->Zone;
	const FName CropId = Bed.Crop;
	// A sick bed gives at least one unit: it was worth the walk.
	const int32 Offered = FMath::Max(1, FMath::RoundToInt(Bed.Units));
	const int32 Taken = GiveProduce.IsBound() && Harvester ? FMath::Clamp(GiveProduce.Execute(Harvester, Produce, Offered), 0, Offered) : Offered;
	if (Taken <= 0)
	{
		return 0;
	}
	const float Before = Bed.Units;
	if (Taken >= Offered)
	{
		Plant(*Farm, Bed);
	}
	else
	{
		Bed.Units = FMath::Max(HydroponicsPrivate::MinUnits, Before - Taken);
	}
	const float Left = Bed.State == EHydroBedState::Ripe ? Bed.Units : 0.f;
	OnRipeUnitsChanged.Broadcast(FarmZone, Produce, Left - Before, false);
	Publish(HydroponicsTags::Event_Hydroponics_Harvested, FarmZone, CropId, static_cast<float>(Taken), Harvester);
	OnFarmChanged.Broadcast(FarmZone);
	return Taken;
}

bool UHydroponicsSubsystem::ClearBed(FGameplayTag Zone, int32 BedIndex, AActor* Worker)
{
	FHydroFarm* Farm = FindFarm(Zone);
	if (!Farm || !Farm->Beds.IsValidIndex(BedIndex) || Farm->Beds[BedIndex].State != EHydroBedState::Dead)
	{
		return false;
	}
	if (Farm->bRunning)
	{
		Plant(*Farm, Farm->Beds[BedIndex]);
	}
	else
	{
		Farm->Beds[BedIndex] = FHydroBed();
	}
	Farm->Nutrients01 = FMath::Min(1.f, Farm->Nutrients01 + UHydroponicsSettings::Get()->NutrientsPerDeadBed);
	const FGameplayTag FarmZone = Farm->Zone;
	Publish(HydroponicsTags::Event_Hydroponics_Tended, FarmZone, NAME_None, 0.f, Worker);
	OnFarmChanged.Broadcast(FarmZone);
	OnWeeded.Broadcast(FarmZone, 1, false, Worker);
	return true;
}

float UHydroponicsSubsystem::Feed(FGameplayTag Zone, float Compost, AActor* Worker)
{
	FHydroFarm* Farm = FindFarm(Zone);
	const float PerUnit = UHydroponicsSettings::Get()->NutrientsPerCompost;
	if (!Farm || Compost <= 0.f || PerUnit <= 0.f)
	{
		return 0.f;
	}
	const float Used = FMath::Min(Compost, (1.f - Farm->Nutrients01) / PerUnit);
	if (Used <= 0.f)
	{
		return 0.f;
	}
	Farm->Nutrients01 = FMath::Min(1.f, Farm->Nutrients01 + Used * PerUnit);
	const FGameplayTag FarmZone = Farm->Zone;
	RefreshTroubles(*Farm, true);
	Publish(HydroponicsTags::Event_Hydroponics_Tended, FarmZone, NAME_None, Used, Worker);
	OnFarmChanged.Broadcast(FarmZone);
	return Used;
}

float UHydroponicsSubsystem::CountCarriedCompost(const AActor* Worker) const
{
	return Worker && CountCompost.IsBound() ? CountCompost.Execute(Worker) : 0.f;
}

float UHydroponicsSubsystem::FeedFromWorker(FGameplayTag Zone, AActor* Worker)
{
	const FHydroFarm* Farm = FindFarm(Zone);
	const float PerUnit = UHydroponicsSettings::Get()->NutrientsPerCompost;
	if (!Farm || !Worker || !TakeCompost.IsBound() || PerUnit <= 0.f)
	{
		return 0.f;
	}
	const float Room = (1.f - Farm->Nutrients01) / PerUnit;
	// Not for a crumb: an item would be used up for nothing.
	return Room < 0.25f ? 0.f : Feed(Zone, TakeCompost.Execute(Worker, Room), Worker);
}

float UHydroponicsSubsystem::Tend(FGameplayTag Zone, float Compost, AActor* Worker)
{
	FHydroFarm* Farm = FindFarm(Zone);
	if (!Farm)
	{
		return 0.f;
	}
	for (int32 Index = 0; Index < Farm->Beds.Num(); ++Index)
	{
		if (ClearBed(Zone, Index, Worker) && Farm->bRunning)
		{
			Plant(*Farm, Farm->Beds[Index], true);
		}
	}
	OnWeeded.Broadcast(FGameplayTag(Farm->Zone), 0, true, Worker);
	return Feed(Zone, Compost, Worker);
}

void UHydroponicsSubsystem::DamageCrops(FGameplayTag Zone, float Health01)
{
	for (FHydroFarm& Farm : Farms)
	{
		if (!Farm.Zone.MatchesTag(Zone) && !Zone.MatchesTag(Farm.Zone))
		{
			continue;
		}
		for (FHydroBed& Bed : Farm.Beds)
		{
			if (Bed.State == EHydroBedState::Growing)
			{
				// The next step buries what is left at zero.
				Bed.Health01 = FMath::Clamp(Bed.Health01 - Health01, 0.f, 1.f);
			}
		}
	}
}

void UHydroponicsSubsystem::ReduceRipe(FGameplayTag Zone, FGameplayTag Produce, float MaxUnits)
{
	FHydroFarm* Farm = FindFarm(Zone);
	float TooMany = Farm ? GetRipeUnits(Zone, Produce) - FMath::Max(0.f, MaxUnits) : 0.f;
	if (TooMany <= HydroponicsPrivate::MinUnits)
	{
		return;
	}
	const FGameplayTag FarmZone = Farm->Zone;
	const float Removed = TooMany;
	for (FHydroBed& Bed : Farm->Beds)
	{
		const FHydroCrop* Crop = Bed.State == EHydroBedState::Ripe ? HydroponicsPrivate::FindCrop(Bed.Crop) : nullptr;
		if (!Crop || Crop->Produce != Produce || TooMany <= 0.f)
		{
			continue;
		}
		const float Taken = FMath::Min(Bed.Units, TooMany);
		TooMany -= Taken;
		Bed.Units -= Taken;
		if (Bed.Units <= HydroponicsPrivate::MinUnits)
		{
			Plant(*Farm, Bed);
		}
	}
	OnRipeUnitsChanged.Broadcast(FarmZone, Produce, -Removed, true);
	OnFarmChanged.Broadcast(FarmZone);
}

// ---- The world around ------------------------------------------------------------------------------

void UHydroponicsSubsystem::SetPower(FGameplayTag Zone, FName Source, bool bOn)
{
	const FHydroFarm* Farm = FindFarm(Zone);
	if (!Farm || GetConditions(Farm->Zone).PowerCuts.Contains(Source) != bOn)
	{
		return;
	}
	TSet<FName>& Cuts = Conditions.FindOrAdd(Farm->Zone).PowerCuts;
	if (bOn)
	{
		Cuts.Remove(Source);
	}
	else
	{
		Cuts.Add(Source);
	}
	RefreshTroubles(*Farm, true);
	OnFarmChanged.Broadcast(FGameplayTag(Farm->Zone));
}

void UHydroponicsSubsystem::SetWaterSupply(FGameplayTag Zone, FName Source, bool bOn)
{
	const FHydroFarm* Farm = FindFarm(Zone);
	if (!Farm || GetConditions(Farm->Zone).WaterCuts.Contains(Source) != bOn)
	{
		return;
	}
	TSet<FName>& Cuts = Conditions.FindOrAdd(Farm->Zone).WaterCuts;
	if (bOn)
	{
		Cuts.Remove(Source);
	}
	else
	{
		Cuts.Add(Source);
	}
	RefreshTroubles(*Farm, true);
	OnFarmChanged.Broadcast(FGameplayTag(Farm->Zone));
}

void UHydroponicsSubsystem::SetInfestation(FGameplayTag Zone, FName Source, float Level01)
{
	const FHydroFarm* Farm = FindFarm(Zone);
	if (!Farm)
	{
		return;
	}
	TMap<FName, float>& Levels = Conditions.FindOrAdd(Farm->Zone).Infestations;
	if (FMath::IsNearlyEqual(Levels.FindRef(Source), Level01, 0.001f))
	{
		return;
	}
	Levels.Add(Source, FMath::Clamp(Level01, 0.f, 1.f));
	RefreshTroubles(*Farm, true);
	OnFarmChanged.Broadcast(FGameplayTag(Farm->Zone));
}

void UHydroponicsSubsystem::RefreshTroubles(const FHydroFarm& Farm, bool bAnnounce)
{
	const FGameplayTag Zone = Farm.Zone;
	TSet<EHydroTrouble>& Announced = Conditions.FindOrAdd(Zone).Announced;
	const TPair<EHydroTrouble, FGameplayTag> All[] = {
		TPair<EHydroTrouble, FGameplayTag>(EHydroTrouble::Light, HydroponicsTags::Hydroponics_Trouble_Light),
		TPair<EHydroTrouble, FGameplayTag>(EHydroTrouble::Water, HydroponicsTags::Hydroponics_Trouble_Water),
		TPair<EHydroTrouble, FGameplayTag>(EHydroTrouble::Nutrients, HydroponicsTags::Hydroponics_Trouble_Nutrients),
		TPair<EHydroTrouble, FGameplayTag>(EHydroTrouble::Infestation, HydroponicsTags::Hydroponics_Trouble_Infestation),
	};
	TArray<FGameplayTag> News;
	for (const TPair<EHydroTrouble, FGameplayTag>& Pair : All)
	{
		if (!IsTroubled(Farm, Pair.Key))
		{
			Announced.Remove(Pair.Key);
		}
		else if (!Announced.Contains(Pair.Key))
		{
			Announced.Add(Pair.Key);
			News.Add(Pair.Value);
		}
	}
	for (const FGameplayTag& Tag : News)
	{
		if (bAnnounce)
		{
			Publish(HydroponicsTags::Event_Hydroponics_Trouble, Zone, NAME_None, 0.f, nullptr, Tag);
		}
	}
}

// ---- Time -----------------------------------------------------------------------------------------

float UHydroponicsSubsystem::GetSpeed(const FHydroFarm& Farm) const
{
	const FConditions& Around = GetConditions(Farm.Zone);
	if (!Farm.bRunning || Around.PowerCuts.Num() > 0 || Farm.Water01 <= 0.f)
	{
		return 0.f;
	}
	const UHydroponicsSettings* Settings = UHydroponicsSettings::Get();
	// Half full is enough.
	const float Food = FMath::Lerp(Settings->SpeedWithoutNutrients, 1.f, FMath::Clamp(Farm.Nutrients01 * 2.f, 0.f, 1.f));
	return Food * (1.f - Around.GetInfestation());
}

void UHydroponicsSubsystem::StepFarm(FHydroFarm& Farm, float Hours)
{
	const UHydroponicsSettings* Settings = UHydroponicsSettings::Get();
	const FConditions Around = GetConditions(Farm.Zone);
	const FGameplayTag Zone = Farm.Zone;
	const bool bPowered = Farm.bRunning && Around.PowerCuts.Num() == 0;
	const float Infestation = Around.GetInfestation();
	const float Speed = GetSpeed(Farm);

	float Appetite = 0.f;
	for (const FHydroBed& Bed : Farm.Beds)
	{
		const FHydroCrop* Crop = Bed.State == EHydroBedState::Growing ? HydroponicsPrivate::FindCrop(Bed.Crop) : nullptr;
		Appetite += Crop ? Crop->Appetite : 0.f;
	}
	Appetite /= FMath::Max(1, Farm.Beds.Num());

	float Water = -Appetite * Hours / FMath::Max(0.1f, Settings->TankLastsHours);
	if (bPowered && Around.WaterCuts.Num() == 0)
	{
		Water += Hours / FMath::Max(0.1f, Settings->TankFillHours);
	}
	Farm.Water01 = FMath::Clamp(Farm.Water01 + Water, 0.f, 1.f);
	Farm.Nutrients01 = FMath::Clamp(Farm.Nutrients01 - Appetite * Speed * Hours / FMath::Max(0.1f, Settings->NutrientsLastHours), 0.f, 1.f);

	float Health = 0.f;
	Health -= Farm.Water01 <= 0.f ? Hours / FMath::Max(0.1f, Settings->DryDeathHours) : 0.f;
	Health -= !bPowered ? Hours / FMath::Max(0.1f, Settings->DarkDeathHours) : 0.f;
	if (Infestation > Settings->SickFromInfestation)
	{
		const float Sick01 = (Infestation - Settings->SickFromInfestation) / FMath::Max(0.01f, 1.f - Settings->SickFromInfestation);
		Health -= Sick01 * Hours / FMath::Max(0.1f, Settings->InfestedDeathHours);
	}
	if (Health >= 0.f)
	{
		Health = Hours / FMath::Max(0.1f, Settings->RecoveryHours);
	}

	struct FNews { FGameplayTag Event; FGameplayTag Produce; FName Crop; float Units; float RipeDelta; };
	TArray<FNews> News;
	for (FHydroBed& Bed : Farm.Beds)
	{
		const FHydroCrop* Crop = HydroponicsPrivate::FindCrop(Bed.Crop);
		if (Bed.State == EHydroBedState::Growing)
		{
			// Already at zero before this step (fire): nothing grows back.
			Bed.Health01 = Crop && Bed.Health01 > 0.f ? FMath::Clamp(Bed.Health01 + Health, 0.f, 1.f) : 0.f;
			if (Bed.Health01 <= 0.f)
			{
				Bed.State = EHydroBedState::Dead;
				Bed.Units = 0.f;
				News.Add({ HydroponicsTags::Event_Hydroponics_BedLost, FGameplayTag(), Bed.Crop, 0.f, 0.f });
				continue;
			}
			Bed.Growth01 += Speed * Hours / FMath::Max(0.5f, Crop->GrowHours);
			if (Bed.Growth01 >= 1.f)
			{
				Bed.Growth01 = 1.f;
				Bed.State = EHydroBedState::Ripe;
				Bed.RipeHoursLeft = Crop->RipeHours;
				Bed.Units = Crop->Yield * FMath::Lerp(0.4f, 1.f, Bed.Health01);
				News.Add({ HydroponicsTags::Event_Hydroponics_Ripe, Crop->Produce, Bed.Crop, Bed.Units, Bed.Units });
			}
		}
		else if (Bed.State == EHydroBedState::Ripe)
		{
			Bed.RipeHoursLeft -= Hours;
			if (Bed.RipeHoursLeft <= 0.f || !Crop)
			{
				News.Add({ HydroponicsTags::Event_Hydroponics_BedLost, Crop ? Crop->Produce : FGameplayTag(), Bed.Crop, Bed.Units, -Bed.Units });
				Bed.State = EHydroBedState::Dead;
				Bed.Units = 0.f;
			}
		}
	}

	// Farm is done moving: listeners may now call back.
	RefreshTroubles(Farm, true);
	for (const FNews& Item : News)
	{
		if (Item.Produce.IsValid() && !FMath::IsNearlyZero(Item.RipeDelta))
		{
			OnRipeUnitsChanged.Broadcast(Zone, Item.Produce, Item.RipeDelta, false);
		}
		Publish(Item.Event, Zone, Item.Crop, Item.Units);
	}
	OnFarmChanged.Broadcast(Zone);
}

void UHydroponicsSubsystem::Simulate(float Hours)
{
	// Small steps: crops must not go from seed to rotten at once.
	while (Hours > 0.f)
	{
		const float Step = FMath::Min(Hours, 0.5f);
		Hours -= Step;
		for (int32 Index = 0; Index < Farms.Num(); ++Index)
		{
			StepFarm(Farms[Index], Step);
		}
	}
}

void UHydroponicsSubsystem::ScheduleNextStep()
{
	UGameClockSubsystem* GameClock = Clock.Get();
	if (!GameClock)
	{
		return;
	}
	const float Interval = FMath::Max(5.f, UHydroponicsSettings::Get()->StepGameSeconds);
	TWeakObjectPtr<UHydroponicsSubsystem> WeakThis(this);
	StepHandle = GameClock->ScheduleNativeIn(Interval, this, [WeakThis, Interval]()
	{
		UHydroponicsSubsystem* Self = WeakThis.Get();
		const UGameClockSubsystem* RunningClock = Self ? Self->Clock.Get() : nullptr;
		if (!RunningClock)
		{
			return;
		}
		const double HourSeconds = RunningClock->HoursToGameSeconds(1.f);
		Self->Simulate(HourSeconds > 0.0 ? static_cast<float>(Interval / HourSeconds) : 0.f);
		Self->ScheduleNextStep();
	});
}

void UHydroponicsSubsystem::RipenAll(FGameplayTag Zone)
{
	if (FHydroFarm* Farm = FindFarm(Zone))
	{
		for (FHydroBed& Bed : Farm->Beds)
		{
			Bed.Growth01 = Bed.State == EHydroBedState::Growing ? 1.f : Bed.Growth01;
		}
		StepFarm(*Farm, 0.01f);
	}
}

void UHydroponicsSubsystem::ResetFarms()
{
	BuildFromSettings();
	OnRestored.Broadcast();
}

void UHydroponicsSubsystem::Publish(const FGameplayTag& EventTag, const FGameplayTag& Zone, FName Crop, float Units, AActor* Instigator, const FGameplayTag& Extra) const
{
	UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	FGameplayTagContainer Details(Zone);
	if (Extra.IsValid())
	{
		Details.AddTag(Extra);
	}
	Bus->PublishEventWithDetails(EventTag, Instigator, Details, Units, Crop, Instigator);
}

// ---- Save -----------------------------------------------------------------------------------------

FInstancedStruct UHydroponicsSubsystem::CaptureState_Implementation() const
{
	FHydroponicsSaveData Data;
	Data.Farms = Farms;
	return FInstancedStruct::Make(Data);
}

void UHydroponicsSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FHydroponicsSaveData* Data = InState.GetPtr<FHydroponicsSaveData>();
	if (!Data)
	{
		return;
	}
	// From the settings first: farms and beds added since the save exist too.
	BuildFromSettings();
	for (const FHydroFarm& Saved : Data->Farms)
	{
		FHydroFarm* Farm = Farms.FindByPredicate([&Saved](const FHydroFarm& F) { return F.Zone == Saved.Zone; });
		if (!Farm)
		{
			continue;
		}
		const int32 Beds = Farm->Beds.Num();
		*Farm = Saved;
		Farm->Beds.SetNum(Beds);
	}
	for (const FHydroFarm& Farm : Farms)
	{
		RefreshTroubles(Farm, false);
	}
	OnRestored.Broadcast();
	for (int32 Index = 0; Index < Farms.Num(); ++Index)
	{
		OnFarmChanged.Broadcast(FGameplayTag(Farms[Index].Zone));
	}
}
