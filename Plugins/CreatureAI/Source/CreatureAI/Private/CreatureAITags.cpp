#include "CreatureAITags.h"

namespace CreatureAITags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Noticed, "Event.Threat.Noticed", "A creature noticed the player.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Lost, "Event.Threat.Lost", "A creature lost track of the player.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Hunting, "Event.Threat.Hunting", "A creature started an active pursuit.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Attack, "Event.Threat.Attack", "A creature attacks.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Moved, "Event.Threat.Moved", "A creature moved while unseen.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Frozen, "Event.Threat.Frozen", "A light-bound creature froze in the light.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Seen, "Event.Threat.Seen", "The player sees a creature (start of a sighting).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Reappeared, "Event.Threat.Reappeared", "A creature shows itself, usually behind the player.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Lure, "Event.Threat.Lure", "A creature played a lure sound.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Disturb, "Event.Threat.Disturb", "Lights around Location should sputter.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Spawned, "Event.Threat.Spawned", "The threat director spawned a creature.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Heard, "Event.Threat.Heard", "A creature that did not know about the player heard them.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Wounded, "Event.Threat.Wounded", "A creature is badly hurt and runs away.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Threat_Killed, "Event.Threat.Killed", "A creature died.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Atmosphere_BuildUp, "Event.Atmosphere.BuildUp", "Ambience pacing: the calm is over.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Atmosphere_Lull, "Event.Atmosphere.Lull", "Ambience pacing: calm phase.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Atmosphere_Peak, "Event.Atmosphere.Peak", "Ambience pacing: peak phase.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Archetype, "Creature.Archetype", "Creature archetypes.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Archetype_Lightbound, "Creature.Archetype.Lightbound", "Frozen by light, moves only in the dark.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Archetype_Stalker, "Creature.Archetype.Stalker", "Elite: hides when seen, moves through the shadows, reappears behind.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Archetype_Listener, "Creature.Archetype.Listener", "Blind: hunts by sound.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Archetype_Mimic, "Creature.Archetype.Mimic", "Lures with voices and noises.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Archetype_Signature, "Creature.Archetype.Signature", "Rare creature that can show up anywhere.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Frozen, "Creature.State.Frozen", "Frozen by light.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Hidden, "Creature.State.Hidden", "Got out of the player's sight.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Ambush, "Creature.State.Ambush", "Waiting at an ambush spot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Revealed, "Creature.State.Revealed", "Showed itself on purpose.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Emboldened, "Creature.State.Emboldened", "Will attack instead of hiding.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Hunting, "Creature.State.Hunting", "Actively pursuing the player.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Awakened, "Creature.State.Awakened", "Its lair went dark: senses the player from twice as far.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Token_Reveal, "Creature.Token.Reveal", "Right to show itself to the player.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Token_Attack, "Creature.Token.Attack", "Right to attack.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Token_ShadowStep, "Creature.Token.ShadowStep", "Right to teleport through the shadows.");
}
