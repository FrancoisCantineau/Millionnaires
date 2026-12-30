#include "CreatureNestsTags.h"

namespace CreatureNestsTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Nest, "Event.Nest", "Creature nest events.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Nest_Seeded, "Event.Nest.Seeded", "A new nest appeared.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Nest_Grew, "Event.Nest.Grew", "A nest reached a new stage (Magnitude = stage).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Nest_Matured, "Event.Nest.Matured", "A nest is mature: it spreads and may spawn creatures.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Nest_Spread, "Event.Nest.Spread", "A mature nest seeded another one.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Nest_Damaged, "Event.Nest.Damaged", "A nest was hurt (Magnitude = health left).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Nest_Destroyed, "Event.Nest.Destroyed", "A nest is gone.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Nest_Discovered, "Event.Nest.Discovered", "A nest was found.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Nest_CreatureSpawned, "Event.Nest.CreatureSpawned", "A creature came out of a nest.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Kind, "Nest.Kind", "Kinds of nests (declared by the game).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage, "Nest.Damage", "What hurts a nest.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Fire, "Nest.Damage.Fire", "Fire: flamethrower, incendiary, burning fuel, a fire incident.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Explosion, "Nest.Damage.Explosion", "Explosives and blasts.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Light, "Nest.Damage.Light", "Strong light: lamps, flares, UV.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Impact, "Nest.Damage.Impact", "Bullets and blows.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Purge, "Nest.Damage.Purge", "A team sent to clean a zone (abstract).");
}
