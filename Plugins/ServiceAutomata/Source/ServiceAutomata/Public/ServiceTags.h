#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of ServiceAutomata (Sender = the automaton's owner actor).
 *  - Event.Service.RequestStarted    a request is being served (Instigator = requester, Name = request id)
 *  - Event.Service.RequestCompleted  a request ended well (same fields)
 *  - Event.Service.RequestRefused    a request was refused (same fields; busy, empty, off, glitch)
 *  - Event.Service.PoweredDown / PoweredUp
 *  - Event.Service.Malfunction       an automaton starts to malfunction (Magnitude = seconds).
 *                                    Atmosphere can add tension on it (rule in the tension profile).
 *  - Event.Service.MalfunctionEnded
 *  - Event.Service.MessCleaned       a mess was cleaned (Sender = the mess owner, Instigator = cleaner)
 * Commands any system may publish (ShipLife, Orchestrator, quests: no bridge needed):
 *  - Event.Service.Command.Request      Name = request id; AdditionalTags = roles (Service.Role.*)
 *                                       of the automata concerned (none = all); Magnitude = radius
 *                                       around Location (0 = anywhere); Instigator = requester.
 *  - Event.Service.Command.Malfunction  same filters; Name ignored; makes them malfunction.
 *  - Event.Service.Command.Reboot       same filters; ends malfunctions with a reboot.
 *
 * Roles and spots: examples below, add your own under Service.Role / Service.Spot.
 */
namespace ServiceTags
{
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Service_RequestStarted);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Service_RequestCompleted);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Service_RequestRefused);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Service_PoweredDown);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Service_PoweredUp);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Service_Malfunction);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Service_MalfunctionEnded);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Service_MessCleaned);

	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Service_Command);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Service_Command_Request);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Service_Command_Malfunction);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Service_Command_Reboot);

	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Role);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Role_Bartender);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Role_Cleaner);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Role_Porter);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Role_Guide);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Role_Steward);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Role_Dispenser);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Role_Medic);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Role_Musician);

	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Spot);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Spot_Counter);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Spot_Shelf);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Spot_Stash);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Spot_Patrol);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Spot_Charger);
	SERVICEAUTOMATA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Service_Spot_Destination);
}
