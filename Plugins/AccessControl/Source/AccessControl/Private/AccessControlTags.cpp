#include "AccessControlTags.h"

namespace AccessControlTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Access_Unlocked, "Event.Access.Unlocked", "A lock opened (method in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Access_Denied, "Event.Access.Denied", "Someone tried a lock without the means.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Access_Forcing, "Event.Access.Forcing", "A lock is being forced (noisy).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Knowledge_Learned, "Event.Knowledge.Learned", "The AdditionalTags are now known (codes, passwords).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Access_Method_Key, "Access.Method.Key", "Opened with a key or badge.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Access_Method_Code, "Access.Method.Code", "Opened with a known code.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Access_Method_Force, "Access.Method.Force", "Forced open with a tool.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Access_Method_Remote, "Access.Method.Remote", "Opened by an event or a script.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Tool_Crowbar, "Item.Tool.Crowbar", "A tool that can force locks.");
}
