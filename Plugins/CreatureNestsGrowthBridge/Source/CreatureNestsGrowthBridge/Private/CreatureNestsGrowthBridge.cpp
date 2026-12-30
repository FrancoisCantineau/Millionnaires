#include "CreatureNestsGrowthBridge.h"

#include "CreatureNestActor.h"
#include "CreatureNestDefinition.h"
#include "CreatureNestSubsystem.h"
#include "CreatureNestsSettings.h"
#include "CreatureNestsTags.h"
#include "GrowthTorchComponent.h"
#include "OrganicGrowthSubsystem.h"
#include "OrganicGrowthTags.h"

#include "Event/GameplayEventBus.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

const FName UCreatureNestsGrowthBridge::ModifierSource(TEXT("CreatureNestsGrowth"));

void UCreatureNestsGrowthBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UCreatureNestSubsystem* Nests = Collection.InitializeDependency<UCreatureNestSubsystem>();
	UOrganicGrowthSubsystem* Growth = Collection.InitializeDependency<UOrganicGrowthSubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	BoundNests = Nests;
	BoundGrowth = Growth;
	if (Growth)
	{
		Growth->OnStepped.AddDynamic(this, &UCreatureNestsGrowthBridge::HandleGrowthStepped);
		Growth->OnGrowthChanged.AddDynamic(this, &UCreatureNestsGrowthBridge::HandleGrowthChanged);
		Growth->OnStageChanged.AddDynamic(this, &UCreatureNestsGrowthBridge::HandleStageChanged);
	}
	if (Bus)
	{
		ScorchedHandle = Bus->SubscribeNative(OrganicGrowthTags::Event_Growth_Scorched, this,
			[this](const FEventContext& Context) { HandleScorched(Context); });
	}
	TorchHandle = UGrowthTorchComponent::OnTorchTouchedNative.AddUObject(this, &UCreatureNestsGrowthBridge::HandleTorchTouched);
	RefreshNestSpeed();
}

void UCreatureNestsGrowthBridge::Deinitialize()
{
	UGrowthTorchComponent::OnTorchTouchedNative.Remove(TorchHandle);
	TorchHandle.Reset();
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		Bus->Unsubscribe(OrganicGrowthTags::Event_Growth_Scorched, ScorchedHandle);
	}
	ScorchedHandle.Reset();
	if (UOrganicGrowthSubsystem* Growth = BoundGrowth.Get())
	{
		Growth->OnStepped.RemoveDynamic(this, &UCreatureNestsGrowthBridge::HandleGrowthStepped);
		Growth->OnGrowthChanged.RemoveDynamic(this, &UCreatureNestsGrowthBridge::HandleGrowthChanged);
		Growth->OnStageChanged.RemoveDynamic(this, &UCreatureNestsGrowthBridge::HandleStageChanged);
		Growth->ClearRateModifiersFromSource(ModifierSource);
	}
	if (UCreatureNestSubsystem* Nests = BoundNests.Get())
	{
		for (const FGameplayTag& Area : SpedAreas)
		{
			Nests->SetZoneGrowthModifier(Area, ModifierSource, 1.f);
		}
	}
	SpedAreas.Reset();
	BoundGrowth.Reset();
	BoundNests.Reset();
	Super::Deinitialize();
}

FGameplayTag UCreatureNestsGrowthBridge::FindArea(const UOrganicGrowthSubsystem& Growth, FGameplayTag Zone)
{
	FGrowthAreaState State;
	while (Zone.IsValid() && !Growth.GetAreaState(Zone, State))
	{
		Zone = Zone.RequestDirectParent();
	}
	return Zone;
}

void UCreatureNestsGrowthBridge::HandleGrowthStepped(float GameHours)
{
	UCreatureNestSubsystem* Nests = BoundNests.Get();
	UOrganicGrowthSubsystem* Growth = BoundGrowth.Get();
	if (!Nests || !Growth)
	{
		return;
	}
	RefreshGrowthSpeed();

	const UCreatureNestsGrowthSettings* Settings = GetDefault<UCreatureNestsGrowthSettings>();
	const float Spores = Settings->SporesPerHour * GameHours;
	if (Spores <= 0.f)
	{
		return;
	}
	TSet<FGameplayTag> Seeded;
	for (const FCreatureNestState& Nest : Nests->GetNests())
	{
		if (Nest.Stage == ECreatureNestStage::Mature)
		{
			Seeded.Add(FindArea(*Growth, Nest.Zone));
		}
	}
	for (const FGameplayTag& Area : Seeded)
	{
		FGrowthAreaState State;
		if (Area.IsValid() && Growth->GetAreaState(Area, State)
			&& State.Level < Settings->SeedUpToLevel && State.ScorchedSecondsLeft <= 0.0)
		{
			Growth->Seed(Area, FMath::Min(Spores, Settings->SeedUpToLevel - State.Level));
		}
	}
}

void UCreatureNestsGrowthBridge::HandleGrowthChanged()
{
	RefreshNestSpeed();
}

void UCreatureNestsGrowthBridge::RefreshNestSpeed()
{
	UCreatureNestSubsystem* Nests = BoundNests.Get();
	const UOrganicGrowthSubsystem* Growth = BoundGrowth.Get();
	if (!Nests || !Growth)
	{
		return;
	}
	const float AtFull = GetDefault<UCreatureNestsGrowthSettings>()->NestGrowthAtFull;
	TSet<FGameplayTag> Gone = MoveTemp(SpedAreas);
	SpedAreas.Reset();
	for (const FGrowthAreaState& State : Growth->GetAreaStates())
	{
		if (State.Level > 0.f)
		{
			Nests->SetZoneGrowthModifier(State.Area, ModifierSource, FMath::Lerp(1.f, AtFull, State.Level));
			SpedAreas.Add(State.Area);
			Gone.Remove(State.Area);
		}
	}
	for (const FGameplayTag& Area : Gone)
	{
		Nests->SetZoneGrowthModifier(Area, ModifierSource, 1.f);
	}
}

void UCreatureNestsGrowthBridge::RefreshGrowthSpeed()
{
	const UCreatureNestSubsystem* Nests = BoundNests.Get();
	UOrganicGrowthSubsystem* Growth = BoundGrowth.Get();
	if (!Nests || !Growth)
	{
		return;
	}
	const UCreatureNestsGrowthSettings* Settings = GetDefault<UCreatureNestsGrowthSettings>();
	TMap<FGameplayTag, float> Pressures;
	for (const TPair<FGameplayTag, float>& Pair : Nests->GetInfestedZones())
	{
		const FGameplayTag Area = FindArea(*Growth, Pair.Key);
		if (Area.IsValid())
		{
			Pressures.FindOrAdd(Area) += Pair.Value;
		}
	}
	// Set again every step: a new game or a loaded save rebuilds the growth's areas.
	Growth->ClearRateModifiersFromSource(ModifierSource);
	for (const TPair<FGameplayTag, float>& Pair : Pressures)
	{
		const float Multiplier = FMath::Min(1.f + Settings->GrowthPerPressure * Pair.Value, Settings->MaxGrowthMultiplier);
		Growth->SetRateModifier(Pair.Key, ModifierSource, Multiplier);
	}
}

void UCreatureNestsGrowthBridge::HandleStageChanged(FGameplayTag Area, EGrowthStage NewStage, EGrowthStage OldStage)
{
	UCreatureNestSubsystem* Nests = BoundNests.Get();
	const UCreatureNestsGrowthSettings* Settings = GetDefault<UCreatureNestsGrowthSettings>();
	if (!Nests || NewStage != EGrowthStage::Consumed || Settings->HatchDefinition.IsNull()
		|| Nests->GetNestCount() >= GetDefault<UCreatureNestsSettings>()->MaxNests || Nests->GetNestsInZone(Area).Num() > 0)
	{
		return;
	}
	if (UCreatureNestDefinition* Definition = Settings->HatchDefinition.LoadSynchronous())
	{
		Nests->SeedNest(Definition, Area);
	}
}

void UCreatureNestsGrowthBridge::HandleScorched(const FEventContext& Context)
{
	UCreatureNestSubsystem* Nests = BoundNests.Get();
	const UCreatureNestsGrowthSettings* Settings = GetDefault<UCreatureNestsGrowthSettings>();
	// The event's Name is the area.
	const FGameplayTag Area = FGameplayTag::RequestGameplayTag(Context.Name, /*ErrorIfNotFound*/ false);
	if (!Nests || !Area.IsValid() || Context.Magnitude < Settings->MinLevelBurnt)
	{
		return;
	}
	Nests->DamageNestsInZone(Area, Settings->NestDamagePerLevelBurnt * Context.Magnitude, CreatureNestsTags::Damage_Fire);
}

void UCreatureNestsGrowthBridge::HandleTorchTouched(AActor* TorchOwner, AActor* Target, float Damage)
{
	ACreatureNestActor* Nest = Cast<ACreatureNestActor>(Target);
	// The delegate is shared by every running game: only ours.
	const UWorld* World = Nest ? Nest->GetWorld() : nullptr;
	if (!World || World->GetGameInstance() != GetGameInstance())
	{
		return;
	}
	Nest->ApplyNestDamage(Damage * GetDefault<UCreatureNestsGrowthSettings>()->TorchDamageScale, CreatureNestsTags::Damage_Fire, TorchOwner);
}
