#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of PlanetWeather (all published by UPlanetWeatherSubsystem).
 *  - Event.Weather.Forecast  an event is coming. Payload = UPlanetWeatherEventDefinition,
 *                            AdditionalTags = its kind + effects, Magnitude = game hours before it starts,
 *                            Name = event id.
 *  - Event.Weather.Started   it begins (ramp in). Magnitude = 0.
 *  - Event.Weather.Peak      it reached full strength. Magnitude = 1.
 *  - Event.Weather.Ended     it is over (or was stopped). Magnitude = 0.
 *  - Event.Weather.Strike    a lightning strike. Magnitude = strength 0..1, Location = the rig (if any).
 *  - Event.Weather.Glitch    an interference burst. Magnitude = strength 0..1, Name = duration in ms.
 * Published by name when the definition has an announcement sound: Event.Intercom.Broadcast
 * (Payload = sound), played by the game's speakers if something listens to it.
 *
 * Effect channels (0..1, summed over the active events, read with GetEffect): the plugin only
 * declares the common ones, add your own under PlanetWeather.Effect in DefaultGameplayTags.ini.
 */
namespace PlanetWeatherTags
{
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weather);
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weather_Forecast);
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weather_Started);
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weather_Peak);
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weather_Ended);
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weather_Strike);
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weather_Glitch);

	/** Root of event kinds (PlanetWeather.Kind.MagneticStorm...: declared by the game). */
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Kind);

	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect);
	/** Cloud storm drawn on the planet (shell). */
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Storm);
	/** Aurorae at the poles (shell). */
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Aurora);
	/** Lightning strikes: how often they come. */
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Lightning);
	/** Colour veil over the planet (shell). */
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Haze);
	/** Electronics: screens, radio, speakers, lamps, flashlight. Also drives glitch bursts. */
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Interference);
	/** The sun is hidden (eclipse, the planet's shadow). Dims the sun light. */
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Darkness);
	/** Solar flare: harsher, whiter sunlight. */
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_SunFlare);
	/** Creatures are restless (read by an AI bridge). */
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Agitation);
	/** Small debris hitting the hull (read by a ship bridge). */
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Debris);
	/** Dread: unease felt by the player (read by an ambience bridge). */
	PLANETWEATHER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Dread);
}
