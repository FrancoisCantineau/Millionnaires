#include "UpgradeTags.h"

namespace UpgradeTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Upgrade, "Upgrade", "Root of upgrade ids.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Recipe, "Recipe", "Root of crafting recipe ids.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Schematic, "Schematic", "Plans found in the world that reveal upgrades and recipes.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat, "Stat", "Stats changed by upgrades and read by bridges.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Material, "Item.Material", "Items used as crafting and upgrade materials.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Upgrade_Station_Workbench, "Upgrade.Station.Workbench", "A workbench where gear is upgraded.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Upgrade_WorkbenchOpened, "Event.Upgrade.WorkbenchOpened", "Someone started using a workbench.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Upgrade_WorkbenchClosed, "Event.Upgrade.WorkbenchClosed", "Someone stopped using a workbench.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Upgrade_Purchased, "Event.Upgrade.Purchased", "An upgrade rank was paid for.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Upgrade_Completed, "Event.Upgrade.Completed", "An upgrade rank is installed.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Upgrade_Crafted, "Event.Upgrade.Crafted", "A recipe was crafted.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Upgrade_Salvaged, "Event.Upgrade.Salvaged", "Items were taken apart for materials.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Upgrade_SchematicLearned, "Event.Upgrade.SchematicLearned", "A schematic was learned.");
}
