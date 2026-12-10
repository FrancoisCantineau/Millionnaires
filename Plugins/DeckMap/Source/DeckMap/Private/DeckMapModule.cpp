#include "Modules/ModuleManager.h"
#include "DeckMapLog.h"
#include "DeckMapTags.h"

DEFINE_LOG_CATEGORY(LogDeckMap);

namespace DeckMapTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_Orbit, "Action.Map.Orbit", "Map screen: orbit the camera (Axis2D).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_Zoom, "Action.Map.Zoom", "Map screen: zoom (Axis1D, + = closer).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_Pan, "Action.Map.Pan", "Map screen: pan (Axis2D).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_RotateLeft, "Action.Map.RotateLeft", "Map screen: turn left while held.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_RotateRight, "Action.Map.RotateRight", "Map screen: turn right while held.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_ZoomIn, "Action.Map.ZoomIn", "Map screen: zoom in while held.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_ZoomOut, "Action.Map.ZoomOut", "Map screen: zoom out while held.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_DeckUp, "Action.Map.DeckUp", "Map screen: focus the deck above.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_DeckDown, "Action.Map.DeckDown", "Map screen: focus the deck below.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_ToggleAllDecks, "Action.Map.ToggleAllDecks", "Map screen: every deck / one deck.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_NextTarget, "Action.Map.NextTarget", "Map screen: select the next marker.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_PreviousTarget, "Action.Map.PreviousTarget", "Map screen: select the previous marker.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_Confirm, "Action.Map.Confirm", "Map screen: click the selection.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Map_Back, "Action.Map.Back", "Map screen: parent map / recentre.");
}

IMPLEMENT_MODULE(FDefaultModuleImpl, DeckMap)
