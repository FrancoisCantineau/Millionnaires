#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of Metro (Sender = the station / train actor when one is loaded, else null).
 *  Published:
 *   - Event.Metro.Station.Restored   a dormant station was restarted (Name = station id, AdditionalTags = its zone)
 *   - Event.Metro.Station.Changed    a station opened or closed for trains (Name = station id, Magnitude = 1 open / 0 closed)
 *   - Event.Metro.Segment.Changed    a track opened or closed (Name = segment id, Magnitude = 1 open / 0 closed, zone in AdditionalTags)
 *   - Event.Metro.Branch.Unlocked    a branch opened for good (branch tag in AdditionalTags)
 *   - Event.Metro.Train.BrokenDown   a train broke down (Name = train id, zone of its segment in AdditionalTags)
 *   - Event.Metro.Train.Repaired     a train runs again (Name = train id)
 *   - Event.Metro.Train.EmergencyStop / Event.Metro.Train.Resumed   a loaded train stopped in a tunnel / left again
 *   - Event.Metro.Train.Arrived      a loaded train stopped at a station (Name = station id)
 *   - Event.Metro.Announcement       something was said on the speakers (Name = first station, Payload = voice
 *                                    when loaded, AdditionalTags = kind). Mirrored on the settings' Announcement
 *                                    Mirror Tag when set (a game's own speaker system).
 *  Listened to:
 *   - Event.Metro.UnlockRequested    unlocks the branches whose tags are in AdditionalTags (plus the
 *                                    settings' Unlock Event Tags, e.g. a shortcut system's own event)
 *   - Event.Metro.RestoreRequested   restarts the station Name (quests, dialogues, terminals)
 *   - Event.Metro.RepairRequested    repairs the train or the segment Name (a Dispatch repair...)
 */
namespace MetroTags
{
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Metro_Station_Restored);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Metro_Station_Changed);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Metro_Segment_Changed);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Metro_Branch_Unlocked);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Metro_Train_BrokenDown);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Metro_Train_Repaired);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Metro_Train_EmergencyStop);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Metro_Train_Resumed);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Metro_Train_Arrived);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Metro_Announcement);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Metro_UnlockRequested);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Metro_RestoreRequested);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Metro_RepairRequested);

	/** Kinds of announcement (FMetroAnnouncement::Kind). */
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Metro_Announcement_Service);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Metro_Announcement_Incident);
	METRO_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Metro_Announcement_Arrival);
}
