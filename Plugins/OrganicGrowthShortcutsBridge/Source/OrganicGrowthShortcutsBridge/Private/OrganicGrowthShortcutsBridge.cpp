#include "OrganicGrowthShortcutsBridge.h"

#include "OrganicGrowthTags.h"
#include "ShortcutSubsystem.h"

#include "Event/GameplayEventBus.h"

#include "Engine/GameInstance.h"

void UOrganicGrowthShortcutsBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Collection.InitializeDependency<UShortcutSubsystem>();
	Super::Initialize(Collection);
	if (Bus)
	{
		BreachHandle = Bus->SubscribeNative(OrganicGrowthTags::Event_Growth_BreachOpened, this,
			[this](const FEventContext& Context) { HandleBreachOpened(Context); });
	}
}

void UOrganicGrowthShortcutsBridge::Deinitialize()
{
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		Bus->Unsubscribe(OrganicGrowthTags::Event_Growth_BreachOpened, BreachHandle);
	}
	Super::Deinitialize();
}

void UOrganicGrowthShortcutsBridge::HandleBreachOpened(const FEventContext& Context)
{
	UShortcutSubsystem* Shortcuts = GetGameInstance() ? GetGameInstance()->GetSubsystem<UShortcutSubsystem>() : nullptr;
	if (!Shortcuts)
	{
		return;
	}
	static const FGameplayTag ShortcutRoot = FGameplayTag::RequestGameplayTag(TEXT("Shortcut"), false);
	if (!ShortcutRoot.IsValid())
	{
		return;
	}
	for (const FGameplayTag& Tag : Context.AdditionalTags)
	{
		if (Tag.MatchesTag(ShortcutRoot) && Tag != ShortcutRoot)
		{
			Shortcuts->UnlockShortcut(Tag);
		}
	}
}
