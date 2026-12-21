#include "TraversalMovesTags.h"

namespace TraversalMovesTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Move, "Traversal.Move", "Traversal Moves: a body move (filters, rule volumes and action gates are asked about it)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Move_Mantle, "Traversal.Move.Mantle", "Climb onto a ledge");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Move_Vault, "Traversal.Move.Vault", "Vault over a low obstacle");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Move_LedgeHang, "Traversal.Move.LedgeHang", "Catch a ledge in mid-air and hang from it");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Move_Ladder, "Traversal.Move.Ladder", "Climb a free ladder (Traversal Ladder Volume)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Move_Slide, "Traversal.Move.Slide", "Sprint slide");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Move_Prone, "Traversal.Move.Prone", "Lie down and crawl");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Move_JumpAssist, "Traversal.Move.JumpAssist", "Coyote time and jump buffer");

	UE_DEFINE_GAMEPLAY_TAG(Event_Traversal_Started, "Event.Traversal.Started");
	UE_DEFINE_GAMEPLAY_TAG(Event_Traversal_Finished, "Event.Traversal.Finished");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Traversal_HardLanding, "Event.Traversal.HardLanding", "A fall ended hard (Magnitude = landing speed cm/s, Name = Roll or Landing)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Traversal_GripSlipping, "Event.Traversal.GripSlipping", "Hanging from a ledge too long: about to let go (Magnitude = seconds left)");

	UE_DEFINE_GAMEPLAY_TAG(Action_Move, "Action.Move");
	UE_DEFINE_GAMEPLAY_TAG(Action_Jump, "Action.Jump");
	UE_DEFINE_GAMEPLAY_TAG(Action_Crouch, "Action.Crouch");
	UE_DEFINE_GAMEPLAY_TAG(Action_Sprint, "Action.Sprint");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Prone, "Action.Prone", "Input: lie down / get up (Traversal Moves)");
}
