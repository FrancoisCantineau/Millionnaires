#include "Dispatch/Core/DispatchTags.h"

namespace DispatchTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Offer_Added, "Event.Dispatch.Offer.Added", "The ship offers a new mission.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Mission_Accepted, "Event.Dispatch.Mission.Accepted", "A team left on a mission.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Mission_Completed, "Event.Dispatch.Mission.Completed", "A team came back with (part of) the objective.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Mission_Failed, "Event.Dispatch.Mission.Failed", "A mission failed (or nobody came back).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Agent_Injured, "Event.Dispatch.Agent.Injured", "A crew member got hurt on a mission.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Agent_Missing, "Event.Dispatch.Agent.Missing", "A crew member is lost in a zone (zone in AdditionalTags): can be found again.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Agent_Dead, "Event.Dispatch.Agent.Dead", "A crew member died.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Agent_Returned, "Event.Dispatch.Agent.Returned", "A crew member is back in the ship.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Agent_Recruited, "Event.Dispatch.Agent.Recruited", "A new crew member joined.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Agent_Found, "Event.Dispatch.Agent.Found", "A missing crew member was found.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Agent_Panicked, "Event.Dispatch.Agent.Panicked", "A crew member panicked on a mission (too much stress).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Agent_Fled, "Event.Dispatch.Agent.Fled", "A crew member ran off and hides in a zone (zone in AdditionalTags): can be found again.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Agent_Resting, "Event.Dispatch.Agent.Resting", "A crew member was sent to sleep.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Supply_Low, "Event.Dispatch.Supply.Low", "A control room supply runs low (resource in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Supply_Out, "Event.Dispatch.Supply.Out", "A control room supply is out: the crew suffers.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dispatch_Supply_Deposited, "Event.Dispatch.Supply.Deposited", "The player put supplies in the control room stores (resource in AdditionalTags, units in Magnitude).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Log_Radio, "Dispatch.Log.Radio", "Crew talking on the radio.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Log_Alert, "Dispatch.Log.Alert", "Bad news: injury, loss, shortage.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Log_Report, "Dispatch.Log.Report", "End of mission report.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Log_System, "Dispatch.Log.System", "Control room system message.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Mission_Scavenge, "Dispatch.Mission.Scavenge", "Bring back resources.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Mission_Repair, "Dispatch.Mission.Repair", "Fix something out there.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Mission_Rescue, "Dispatch.Mission.Rescue", "Find a missing crew member.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Mission_Explore, "Dispatch.Mission.Explore", "Scout an unknown zone.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Condition_Wounded, "Dispatch.Condition.Wounded", "Lasting wound.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Condition_Shaken, "Dispatch.Condition.Shaken", "Saw something terrible.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Gear_Weapon, "Dispatch.Gear.Weapon", "Weapon carried on missions.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Gear_Armor, "Dispatch.Gear.Armor", "Protection carried on missions.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Gear_Tool, "Dispatch.Gear.Tool", "Tool carried on missions.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Resource_Food, "Resource.Food", "Food rations.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Resource_Medical, "Resource.Medical", "Medical supplies.");
}
