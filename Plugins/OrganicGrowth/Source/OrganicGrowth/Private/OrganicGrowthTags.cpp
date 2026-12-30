#include "OrganicGrowthTags.h"

namespace OrganicGrowthTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Growth, "Event.Growth", "Root of the organic growth events.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Growth_StageChanged, "Event.Growth.StageChanged", "An area's growth reached a new stage (Magnitude = stage index).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Growth_Spread, "Event.Growth.Spread", "The growth reached a new area from a neighbour.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Growth_Scorched, "Event.Growth.Scorched", "An area's growth was burnt back.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Growth_Cleared, "Event.Growth.Cleared", "A growth obstruction was cut or burnt away.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Growth_Regrown, "Event.Growth.Regrown", "A cleared growth obstruction grew back.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Growth_HeartDestroyed, "Event.Growth.HeartDestroyed", "A growth heart died: its area withers.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Growth_BreachOpened, "Event.Growth.BreachOpened", "The growth ate through a panel (link tags in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Growth_Torch_Started, "Event.Growth.Torch.Started", "A hand torch started burning.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Growth_Torch_Stopped, "Event.Growth.Torch.Stopped", "A hand torch stopped burning.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Growth_Torch_Empty, "Event.Growth.Torch.Empty", "A hand torch ran out of fuel.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Growth_Stage_None, "Growth.Stage.None", "No growth.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Growth_Stage_Spores, "Growth.Stage.Spores", "Spores: stains, a smell, nothing in the way yet.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Growth_Stage_Creeping, "Growth.Stage.Creeping", "Creeping: veins on walls and floors, first strands.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Growth_Stage_Overgrown, "Growth.Stage.Overgrown", "Overgrown: doorways close, equipment chokes, panels give way.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Growth_Stage_Consumed, "Growth.Stage.Consumed", "Consumed: the area belongs to the growth.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Growth_Damage_Cut, "Growth.Damage.Cut", "Growth damage: blades, axes, cutters.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Growth_Damage_Burn, "Growth.Damage.Burn", "Growth damage: fire, torches.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Growth_Damage_Blunt, "Growth.Damage.Blunt", "Growth damage: clubs, pipes.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Growth_Damage_Pierce, "Growth.Damage.Pierce", "Growth damage: bullets and other projectiles.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Growth_Torch, "Action.Growth.Torch", "Input: hold to burn growth with the hand torch.");
}
