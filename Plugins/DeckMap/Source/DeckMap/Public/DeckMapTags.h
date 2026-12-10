#pragma once

#include "NativeGameplayTags.h"

/**
 * Input tags the map screen understands when a screen forwards its input
 * (IInputReceiverInterface). Map them in the screen's context input mapping.
 */
namespace DeckMapTags
{
	/** Axis2D: orbit (X = yaw, Y = pitch). */
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_Orbit);
	/** Axis1D: zoom in (+) / out (-). */
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_Zoom);
	/** Axis2D: pan. */
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_Pan);
	/** Held keys (no axis modifier needed): turn and zoom while pressed. */
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_RotateLeft);
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_RotateRight);
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_ZoomIn);
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_ZoomOut);
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_DeckUp);
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_DeckDown);
	/** Show every deck / focus one deck. */
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_ToggleAllDecks);
	/** Next / previous marker or route step (selection without a mouse). */
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_NextTarget);
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_PreviousTarget);
	/** Click the selected room or marker (opens its detail map, a Dispatch offer...). */
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_Confirm);
	/** Back to the parent map / recentre on the player. */
	DECKMAP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Map_Back);
}
