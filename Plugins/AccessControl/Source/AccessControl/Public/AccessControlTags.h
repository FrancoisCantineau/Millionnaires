#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of AccessControl.
 *  Published (Sender = the locked actor, Instigator = who):
 *   - Event.Access.Unlocked   a lock opened (how: Access.Method.* in AdditionalTags)
 *   - Event.Access.Denied     someone tried without the means
 *   - Event.Access.Forcing    a lock is being forced (noisy)
 *  Listened to:
 *   - Event.Knowledge.Learned  the AdditionalTags are now known (codes, passwords). Published by
 *                              readable documents, dialogues, terminals...
 */
namespace AccessControlTags
{
	ACCESSCONTROL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Access_Unlocked);
	ACCESSCONTROL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Access_Denied);
	ACCESSCONTROL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Access_Forcing);
	ACCESSCONTROL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Knowledge_Learned);

	ACCESSCONTROL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Access_Method_Key);
	ACCESSCONTROL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Access_Method_Code);
	ACCESSCONTROL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Access_Method_Force);
	ACCESSCONTROL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Access_Method_Remote);

	/** Default category of items able to force a lock (UItemDefinition::Categories). */
	ACCESSCONTROL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Tool_Crowbar);
}
