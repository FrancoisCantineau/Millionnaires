#pragma once

#include "NativeGameplayTags.h"

/**
 * Tags of Traversal Moves.
 *
 * Moves (Traversal.Move.*): what filters, rule volumes and action gates are asked about before a
 * move starts (and every frame while it lasts). Put them in an IActionGateInterface's blocked list
 * (for example a duct's crawl component) to forbid a move there.
 *
 * Event bus (Sender = Instigator = the character):
 *   Event.Traversal.Started    a move started   (Name = Mantle, Vault, LedgeHang, Ladder, Slide, Prone;
 *                                                AdditionalTags = its Traversal.Move.* tag)
 *   Event.Traversal.Finished   it ended         (same Name and tags; Magnitude 1 = completed, 0 = cancelled)
 *   Event.Traversal.HardLanding  a fall ended hard (Magnitude = landing speed in cm/s after a roll's
 *                                                reduction; Name = Roll or Landing)
 *   Event.Traversal.GripSlipping hanging too long, the hands are about to let go (Magnitude = seconds left)
 * Started / Finished are the same tags as the TraversalSystem plugin's (ladder actors, ducts): a
 * listener (tutorial, tension) does not need to know which plugin moved the body.
 */
namespace TraversalMovesTags
{
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Move);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Move_Mantle);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Move_Vault);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Move_LedgeHang);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Move_Ladder);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Move_Slide);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Move_Prone);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Move_JumpAssist);

	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Traversal_Started);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Traversal_Finished);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Traversal_HardLanding);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Traversal_GripSlipping);

	/** Inputs read by default (the pawn forwards them through IInputReceiverInterface). */
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Move);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Jump);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Crouch);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Sprint);
	TRAVERSALMOVES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Prone);
}
