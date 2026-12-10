#include "LootTags.h"

namespace LootTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Loot_Opened, "Event.Loot.Opened", "A container was opened (and searched).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Loot_Taken, "Event.Loot.Taken", "Items were taken from a container.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Loot_Locked, "Event.Loot.Locked", "Someone tried a locked container.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Loot_Empty, "Event.Loot.Empty", "A container was found empty.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Loot_InjectItem, "Event.Loot.InjectItem", "Request: put Payload (an item) into Sender (a container).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Container, "Container", "Kinds of loot containers.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Container_Locker, "Container.Locker", "Crew or staff locker.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Container_Fridge, "Container.Fridge", "Fridge, cold room shelf: food.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Container_Toolbox, "Container.Toolbox", "Toolbox, workbench drawer: tools, parts.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Container_Medical, "Container.Medical", "Medical cabinet: care.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Container_Desk, "Container.Desk", "Desk drawer: documents, keys, small items.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Container_Luggage, "Container.Luggage", "Passenger luggage: valuables, clothes.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Container_Body, "Container.Body", "A body that can be searched.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Container_Safe, "Container.Safe", "Safe: rare, valuable, usually locked.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Container_Crate, "Container.Crate", "Cargo crate: supplies in bulk.");
}
