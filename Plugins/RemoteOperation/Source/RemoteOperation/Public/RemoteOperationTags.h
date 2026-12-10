#pragma once

#include "NativeGameplayTags.h"

/**
 * Tags of Remote Operation. Subscribe to "Event.Remote" with child tags to get every event.
 *
 * Event bus (Sender = the machine, Instigator = the operator's body unless said otherwise):
 *   Event.Remote.Linked            the controller is plugged and the machine answers
 *   Event.Remote.Unlinked          the link ended (Name = reason: Player, BodyHit, SignalLost,
 *                                  BatteryEmpty, MachineDestroyed, Switched, Forced)
 *   Event.Remote.BodyHit           the body was hit while operating: the cable is yanked
 *   Event.Remote.SignalLost        the machine went out of radio range (it stays where it is)
 *   Event.Remote.MachineLost       its battery died away from home: someone has to fetch it
 *   Event.Remote.MachineDestroyed  integrity reached 0
 *   Event.Remote.MachineRecovered  fetched by hand and put back on its dock (Instigator = who)
 *   Event.Remote.Noise             lure noise (Location, Magnitude = loudness)
 *   Event.Remote.Marked            something was scanned and marked (Instigator = the marked actor)
 *   Event.Remote.Used              the machine used something (Instigator = the used actor)
 *
 * Item.Tool.RemoteController: item category of the held controller ports ask for.
 */
namespace RemoteOperationTags
{
	REMOTEOPERATION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Remote);
	REMOTEOPERATION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Remote_Linked);
	REMOTEOPERATION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Remote_Unlinked);
	REMOTEOPERATION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Remote_BodyHit);
	REMOTEOPERATION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Remote_SignalLost);
	REMOTEOPERATION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Remote_MachineLost);
	REMOTEOPERATION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Remote_MachineDestroyed);
	REMOTEOPERATION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Remote_MachineRecovered);
	REMOTEOPERATION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Remote_Noise);
	REMOTEOPERATION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Remote_Marked);
	REMOTEOPERATION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Remote_Used);
	REMOTEOPERATION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Tool_RemoteController);
}
