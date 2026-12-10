#include "AtmosphereTags.h"

namespace AtmosphereTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Atmosphere, "Event.Atmosphere", "Atmosphere events (tension, pacing, scares).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Atmosphere_TensionChanged, "Event.Atmosphere.TensionChanged", "The tension band changed (band tag in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Atmosphere_Peak, "Event.Atmosphere.Peak", "Pacing: the scene peaked.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Atmosphere_Lull, "Event.Atmosphere.Lull", "Pacing: forced calm after a peak.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Atmosphere_BuildUp, "Event.Atmosphere.BuildUp", "Pacing: tension may build again.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Atmosphere_Scare, "Event.Atmosphere.Scare", "A scare played (Location = where).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Atmosphere_Tension_Calm, "Atmosphere.Tension.Calm", "Tension band: calm.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Atmosphere_Tension_Uneasy, "Atmosphere.Tension.Uneasy", "Tension band: uneasy.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Atmosphere_Tension_Tense, "Atmosphere.Tension.Tense", "Tension band: tense.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Atmosphere_Tension_Panic, "Atmosphere.Tension.Panic", "Tension band: panic.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Atmosphere_Scare, "Atmosphere.Scare", "Scare commands for bridges.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Atmosphere_Scare_LightSputter, "Atmosphere.Scare.LightSputter", "Lamps near the location sputter.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Atmosphere_Scare_LightBlackout, "Atmosphere.Scare.LightBlackout", "Lamps near the location die for a moment.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Atmosphere_Scare_LightCascade, "Atmosphere.Scare.LightCascade", "Lamps die one after the other away from the location.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Atmosphere_Scare_SpeakerGlitch, "Atmosphere.Scare.SpeakerGlitch", "The nearest speaker plays the scare payload.");
}
