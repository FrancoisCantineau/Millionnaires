#pragma once

#include "NativeGameplayTags.h"

/**
 * Upgrades tags.
 *  Upgrade                          root of upgrade ids (Upgrade.Flashlight.Battery...)
 *  Recipe                           root of recipe ids (Recipe.Ammo.Pistol...)
 *  Schematic                        root of schematics: plans to find before an upgrade shows up
 *  Stat                             root of the stats bridges read (Stat.Flashlight.Range...)
 *  Item.Material                    items used as materials (scrap, wires, optics...)
 *  Upgrade.Station.Workbench        the default station tag of AUpgradeWorkbench
 *  Event.Upgrade.WorkbenchOpened    Sender = workbench, Instigator = user
 *  Event.Upgrade.WorkbenchClosed    Sender = workbench, Instigator = user
 *  Event.Upgrade.Purchased          Sender = workbench, Instigator = buyer, AdditionalTags = upgrade id, Magnitude = rank
 *  Event.Upgrade.Completed          Sender = workbench (may be null), AdditionalTags = upgrade id, Magnitude = rank (work done)
 *  Event.Upgrade.Crafted            Sender = workbench, Instigator = crafter, AdditionalTags = recipe id (+ its action), Magnitude = count
 *  Event.Upgrade.Salvaged           Sender = workbench, Instigator = user, Payload = item salvaged, Magnitude = count
 *  Event.Upgrade.SchematicLearned   AdditionalTags = schematic
 */
namespace UpgradeTags
{
	UPGRADES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Upgrade);
	UPGRADES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Recipe);
	UPGRADES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Schematic);
	UPGRADES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat);
	UPGRADES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Material);
	UPGRADES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Upgrade_Station_Workbench);
	UPGRADES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Upgrade_WorkbenchOpened);
	UPGRADES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Upgrade_WorkbenchClosed);
	UPGRADES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Upgrade_Purchased);
	UPGRADES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Upgrade_Completed);
	UPGRADES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Upgrade_Crafted);
	UPGRADES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Upgrade_Salvaged);
	UPGRADES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Upgrade_SchematicLearned);
}
