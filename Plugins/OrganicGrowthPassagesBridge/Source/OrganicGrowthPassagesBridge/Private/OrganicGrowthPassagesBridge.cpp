#include "OrganicGrowthPassagesBridge.h"

#include "OrganicGrowthPassagesTags.h"
#include "OrganicGrowthSubsystem.h"
#include "OrganicGrowthTags.h"
#include "PassageSubsystem.h"

#include "Event/GameplayEventBus.h"

#include "Engine/GameInstance.h"

void UOrganicGrowthPassagesBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UOrganicGrowthSubsystem* GrowthSubsystem = Collection.InitializeDependency<UOrganicGrowthSubsystem>();
	Collection.InitializeDependency<UPassageSubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	Growth = GrowthSubsystem;
	if (GrowthSubsystem)
	{
		GrowthSubsystem->OnStageChanged.AddDynamic(this, &UOrganicGrowthPassagesBridge::HandleStageChanged);
		GrowthSubsystem->OnGrowthRestored.AddDynamic(this, &UOrganicGrowthPassagesBridge::HandleGrowthRestored);
	}
	if (Bus)
	{
		BreachHandle = Bus->SubscribeNative(OrganicGrowthTags::Event_Growth_BreachOpened, this,
			[this](const FEventContext& Context) { HandleBreachOpened(Context); });
	}
	RefreshSeals();
}

void UOrganicGrowthPassagesBridge::Deinitialize()
{
	if (UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get())
	{
		GrowthSubsystem->OnStageChanged.RemoveDynamic(this, &UOrganicGrowthPassagesBridge::HandleStageChanged);
		GrowthSubsystem->OnGrowthRestored.RemoveDynamic(this, &UOrganicGrowthPassagesBridge::HandleGrowthRestored);
	}
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		Bus->Unsubscribe(OrganicGrowthTags::Event_Growth_BreachOpened, BreachHandle);
	}
	Growth.Reset();
	Super::Deinitialize();
}

void UOrganicGrowthPassagesBridge::RefreshSeals()
{
	UPassageSubsystem* Passages = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPassageSubsystem>() : nullptr;
	const UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	if (!Passages || !GrowthSubsystem)
	{
		return;
	}
	const EGrowthStage SealStage = GetDefault<UOrganicGrowthPassagesSettings>()->SealStage;
	TArray<FPassageSeal> Seals;
	if (SealStage != EGrowthStage::None)
	{
		for (const FGrowthAreaState& State : GrowthSubsystem->GetAreaStates())
		{
			if (static_cast<uint8>(State.Stage) >= static_cast<uint8>(SealStage))
			{
				FPassageSeal& Seal = Seals.AddDefaulted_GetRef();
				Seal.Zone = State.Area;
				Seal.Floor = -1;
				Seal.Reason = OrganicGrowthPassagesTags::Passage_Seal_Growth;
			}
		}
	}
	Passages->SetSealsForReason(OrganicGrowthPassagesTags::Passage_Seal_Growth, Seals);
}

void UOrganicGrowthPassagesBridge::HandleStageChanged(FGameplayTag Area, EGrowthStage NewStage, EGrowthStage OldStage)
{
	RefreshSeals();
}

void UOrganicGrowthPassagesBridge::HandleGrowthRestored()
{
	RefreshSeals();
}

void UOrganicGrowthPassagesBridge::HandleBreachOpened(const FEventContext& Context)
{
	if (!GetDefault<UOrganicGrowthPassagesSettings>()->bBreachesOpenPassages)
	{
		return;
	}
	UPassageSubsystem* Passages = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPassageSubsystem>() : nullptr;
	if (!Passages)
	{
		return;
	}
	static const FGameplayTag ZoneRoot = FGameplayTag::RequestGameplayTag(TEXT("Zone"), false);
	for (const FGameplayTag& Tag : Context.AdditionalTags)
	{
		// The breach's area rides along: it is not a link.
		if (ZoneRoot.IsValid() && Tag.MatchesTag(ZoneRoot))
		{
			continue;
		}
		Passages->OpenPassages(Tag, NAME_None, false);
	}
}
