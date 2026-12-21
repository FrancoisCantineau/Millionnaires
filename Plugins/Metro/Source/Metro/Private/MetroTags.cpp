#include "MetroTags.h"

namespace MetroTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Metro_Station_Restored, "Event.Metro.Station.Restored", "A dormant metro station was restarted (Name = station id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Metro_Station_Changed, "Event.Metro.Station.Changed", "A metro station opened or closed for trains (Name = station id, Magnitude 1 open / 0 closed).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Metro_Segment_Changed, "Event.Metro.Segment.Changed", "A metro track opened or closed (Name = segment id, Magnitude 1 open / 0 closed).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Metro_Branch_Unlocked, "Event.Metro.Branch.Unlocked", "A metro branch opened for good (branch tag in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Metro_Train_BrokenDown, "Event.Metro.Train.BrokenDown", "A metro train broke down (Name = train id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Metro_Train_Repaired, "Event.Metro.Train.Repaired", "A metro train runs again (Name = train id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Metro_Train_EmergencyStop, "Event.Metro.Train.EmergencyStop", "A metro train stopped between two stations.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Metro_Train_Resumed, "Event.Metro.Train.Resumed", "A metro train left again after an emergency stop.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Metro_Train_Arrived, "Event.Metro.Train.Arrived", "A metro train stopped at a station (Name = station id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Metro_Announcement, "Event.Metro.Announcement", "Something was said on the metro speakers (Name = station, Payload = voice).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Metro_UnlockRequested, "Event.Metro.UnlockRequested", "Unlocks the metro branches whose tags are in AdditionalTags.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Metro_RestoreRequested, "Event.Metro.RestoreRequested", "Restarts the metro station Name.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Metro_RepairRequested, "Event.Metro.RepairRequested", "Repairs the metro train or segment Name.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Metro_Announcement_Service, "Metro.Announcement.Service", "Service news (station back, line open).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Metro_Announcement_Incident, "Metro.Announcement.Incident", "Something wrong on the network (breakdown, cut).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Metro_Announcement_Arrival, "Metro.Announcement.Arrival", "A train arrives at a station.");
}
