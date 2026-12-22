#include "OrganicGrowthZoneBridge.h"

#include "OrganicGrowthSubsystem.h"
#include "ZoneResourceSubsystem.h"

#include "Engine/GameInstance.h"
#include "NativeGameplayTags.h"

const FName UOrganicGrowthZoneBridge::DangerSource(TEXT("Growth"));

// Resources of the default rules (the project lists them in Config/Tags/ZoneResources.ini). Native so
// the settings' defaults never look tags up too early.
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_OrganicGrowthZone_Resource_Food, "Resource.Food");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_OrganicGrowthZone_Resource_Medical, "Resource.Medical");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_OrganicGrowthZone_Resource_Parts, "Resource.Parts");

UOrganicGrowthZoneSettings::UOrganicGrowthZoneSettings()
{
	FGrowthSpoilRule Food;
	Food.Resource = TAG_OrganicGrowthZone_Resource_Food;
	Food.UnitsPerHourAtFull = 2.f;
	SpoilRules.Add(Food);

	FGrowthSpoilRule Medical;
	Medical.Resource = TAG_OrganicGrowthZone_Resource_Medical;
	Medical.UnitsPerHourAtFull = 0.5f;
	SpoilRules.Add(Medical);

	FGrowthSpoilRule Parts;
	Parts.Resource = TAG_OrganicGrowthZone_Resource_Parts;
	Parts.UnitsPerHourAtFull = 0.25f;
	SpoilRules.Add(Parts);
}

void UOrganicGrowthZoneBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UOrganicGrowthSubsystem* GrowthSubsystem = Collection.InitializeDependency<UOrganicGrowthSubsystem>();
	Collection.InitializeDependency<UZoneResourceSubsystem>();
	Super::Initialize(Collection);

	Growth = GrowthSubsystem;
	if (GrowthSubsystem)
	{
		GrowthSubsystem->OnStepped.AddDynamic(this, &UOrganicGrowthZoneBridge::HandleGrowthStepped);
		GrowthSubsystem->OnGrowthChanged.AddDynamic(this, &UOrganicGrowthZoneBridge::HandleGrowthChanged);
	}
	RefreshDanger();
}

void UOrganicGrowthZoneBridge::Deinitialize()
{
	if (UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get())
	{
		GrowthSubsystem->OnStepped.RemoveDynamic(this, &UOrganicGrowthZoneBridge::HandleGrowthStepped);
		GrowthSubsystem->OnGrowthChanged.RemoveDynamic(this, &UOrganicGrowthZoneBridge::HandleGrowthChanged);
	}
	if (UZoneResourceSubsystem* Zones = GetGameInstance() ? GetGameInstance()->GetSubsystem<UZoneResourceSubsystem>() : nullptr)
	{
		for (const FGameplayTag& Area : ShownAreas)
		{
			Zones->SetDangerModifier(Area, DangerSource, 0.f);
		}
	}
	ShownAreas.Reset();
	Growth.Reset();
	Super::Deinitialize();
}

void UOrganicGrowthZoneBridge::HandleGrowthStepped(float GameHours)
{
	const UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	UZoneResourceSubsystem* Zones = GetGameInstance() ? GetGameInstance()->GetSubsystem<UZoneResourceSubsystem>() : nullptr;
	if (!GrowthSubsystem || !Zones || GameHours <= 0.f)
	{
		return;
	}
	const UOrganicGrowthZoneSettings* Settings = GetDefault<UOrganicGrowthZoneSettings>();
	for (const FGrowthAreaState& State : GrowthSubsystem->GetAreaStates())
	{
		if (static_cast<uint8>(State.Stage) < static_cast<uint8>(Settings->SpoilFromStage) || State.Stage == EGrowthStage::None)
		{
			continue;
		}
		for (const FGrowthSpoilRule& Rule : Settings->SpoilRules)
		{
			const float Amount = Rule.UnitsPerHourAtFull * State.Level * GameHours;
			if (Rule.Resource.IsValid() && Amount > 0.f)
			{
				Zones->TakeResource(State.Area, Rule.Resource, Amount, true);
			}
		}
	}
}

void UOrganicGrowthZoneBridge::HandleGrowthChanged()
{
	RefreshDanger();
}

void UOrganicGrowthZoneBridge::RefreshDanger()
{
	const UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	UZoneResourceSubsystem* Zones = GetGameInstance() ? GetGameInstance()->GetSubsystem<UZoneResourceSubsystem>() : nullptr;
	if (!GrowthSubsystem || !Zones)
	{
		return;
	}
	const float DangerAtFull = GetDefault<UOrganicGrowthZoneSettings>()->DangerAtFull;
	TSet<FGameplayTag> Gone = MoveTemp(ShownAreas);
	ShownAreas.Reset();
	for (const FGrowthAreaState& State : GrowthSubsystem->GetAreaStates())
	{
		// Value 0 removes the modifier.
		Zones->SetDangerModifier(State.Area, DangerSource, DangerAtFull * State.Level);
		ShownAreas.Add(State.Area);
		Gone.Remove(State.Area);
	}
	// Areas that no longer exist (new game, loaded save).
	for (const FGameplayTag& Area : Gone)
	{
		Zones->SetDangerModifier(Area, DangerSource, 0.f);
	}
}
