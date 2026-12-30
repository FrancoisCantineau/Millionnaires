#include "ShortcutTags.h"

namespace ShortcutTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Shortcut_UnlockRequested, "Event.Shortcut.UnlockRequested", "Asks the shortcuts plugin to open the shortcuts listed in AdditionalTags.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Shortcut_Unlocked, "Event.Shortcut.Unlocked", "A shortcut opened (its tag in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Shortcut_Spotted, "Event.Shortcut.Spotted", "The player found a shortcut that is still shut (its tag in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Shortcut_StepDone, "Event.Shortcut.StepDone", "One step of a shortcut is done (Magnitude = steps done).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Shortcut_WrongSide, "Event.Shortcut.WrongSide", "Someone tried a shortcut from the side it does not open from.");
}
