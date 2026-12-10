#pragma once

#include "NativeGameplayTags.h"

/**
 * Tags owned by LootSystem, declared natively so the plugin works without editing the project's
 * tag list.
 *
 * Events on the GameplayEventBus (Sender = container, Instigator = the player, Location = container):
 *  - Event.Loot.Opened   a container was opened (searching makes noise: the tension and the AI hear it)
 *  - Event.Loot.Taken    items were taken (Payload = first item taken)
 *  - Event.Loot.Locked   someone tried a locked container
 *  - Event.Loot.Empty    a container was found empty
 * Event.Loot.InjectItem is listened to: Sender = target container, Payload = UItemDefinition.
 *
 * Container kinds (FLootQuery::ContainerTags): Container.Locker, Container.Fridge, Container.Toolbox,
 * Container.Medical, Container.Desk, Container.Luggage, Container.Body, Container.Safe, Container.Crate.
 */
namespace LootTags
{
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Loot_Opened);
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Loot_Taken);
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Loot_Locked);
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Loot_Empty);
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Loot_InjectItem);

	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Container);
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Container_Locker);
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Container_Fridge);
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Container_Toolbox);
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Container_Medical);
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Container_Desk);
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Container_Luggage);
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Container_Body);
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Container_Safe);
	LOOTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Container_Crate);
}
