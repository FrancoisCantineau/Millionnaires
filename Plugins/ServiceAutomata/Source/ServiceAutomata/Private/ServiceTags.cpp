#include "ServiceTags.h"

namespace ServiceTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Service_RequestStarted, "Event.Service.RequestStarted", "A service automaton starts a request (Name = request id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Service_RequestCompleted, "Event.Service.RequestCompleted", "A service automaton finished a request (Name = request id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Service_RequestRefused, "Event.Service.RequestRefused", "A service automaton refused a request (Name = request id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Service_PoweredDown, "Event.Service.PoweredDown", "A service automaton lost its power.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Service_PoweredUp, "Event.Service.PoweredUp", "A service automaton rebooted.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Service_Malfunction, "Event.Service.Malfunction", "A service automaton starts to malfunction (Magnitude = seconds).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Service_MalfunctionEnded, "Event.Service.MalfunctionEnded", "A service automaton works normally again.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Service_MessCleaned, "Event.Service.MessCleaned", "A mess was cleaned (Sender = mess owner, Instigator = cleaner).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Service_Command, "Event.Service.Command", "Commands to service automata, published by any system.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Service_Command_Request, "Event.Service.Command.Request", "Automata with the roles in AdditionalTags run request Name.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Service_Command_Malfunction, "Event.Service.Command.Malfunction", "Automata with the roles in AdditionalTags start to malfunction.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Service_Command_Reboot, "Event.Service.Command.Reboot", "Automata with the roles in AdditionalTags reboot (malfunction ends).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Role, "Service.Role", "What a service automaton does (buttons and commands find automata by role).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Role_Bartender, "Service.Role.Bartender", "Pours drinks behind a bar.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Role_Cleaner, "Service.Role.Cleaner", "Cleans messes.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Role_Porter, "Service.Role.Porter", "Carries items to a stash.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Role_Guide, "Service.Role.Guide", "Leads the way.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Role_Steward, "Service.Role.Steward", "Room service: comes to the caller.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Role_Dispenser, "Service.Role.Dispenser", "A machine that serves items.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Role_Medic, "Service.Role.Medic", "Treats wounds.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Role_Musician, "Service.Role.Musician", "Plays music.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Spot, "Service.Spot", "Places service automata go to.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Spot_Counter, "Service.Spot.Counter", "Where a bartender serves.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Spot_Shelf, "Service.Spot.Shelf", "Where a bartender takes bottles.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Spot_Stash, "Service.Spot.Stash", "A locker a porter fills (its owner has an inventory).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Spot_Patrol, "Service.Spot.Patrol", "Patrol points.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Spot_Charger, "Service.Spot.Charger", "A charging dock.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Service_Spot_Destination, "Service.Spot.Destination", "Where a guide leads (use child tags per place).");
}
