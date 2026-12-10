#pragma once

#include "NativeGameplayTags.h"

/**
 * Tags owned by the Atmosphere plugin.
 *
 * Published on the GameplayEventBus:
 *  - Event.Atmosphere.TensionChanged  the tension band changed; new band tag in AdditionalTags
 *  - Event.Atmosphere.Peak            pacing: the scene peaked (creatures may be aggressive)
 *  - Event.Atmosphere.Lull            pacing: forced calm after a peak (creatures back off, no scares)
 *  - Event.Atmosphere.BuildUp         pacing: calm is over, tension may build again
 *  - Event.Atmosphere.Scare           a scare sound played (Location = where); the scare's own
 *                                     tag (e.g. Atmosphere.Scare.LightSputter) is in AdditionalTags
 *
 * Scare commands (in a scare's EventTags; bridges act on them, Location = scare location):
 *  - Atmosphere.Scare.LightSputter    a few lamps near the location sputter
 *  - Atmosphere.Scare.LightBlackout   lamps near the location die for a moment
 *  - Atmosphere.Scare.LightCascade    lamps die one after the other away from the location
 *  - Atmosphere.Scare.SpeakerGlitch   the nearest speaker plays the scare payload sound
 */
namespace AtmosphereTags
{
	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Atmosphere);
	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Atmosphere_TensionChanged);
	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Atmosphere_Peak);
	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Atmosphere_Lull);
	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Atmosphere_BuildUp);
	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Atmosphere_Scare);

	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Atmosphere_Tension_Calm);
	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Atmosphere_Tension_Uneasy);
	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Atmosphere_Tension_Tense);
	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Atmosphere_Tension_Panic);

	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Atmosphere_Scare);
	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Atmosphere_Scare_LightSputter);
	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Atmosphere_Scare_LightBlackout);
	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Atmosphere_Scare_LightCascade);
	ATMOSPHERE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Atmosphere_Scare_SpeakerGlitch);
}
