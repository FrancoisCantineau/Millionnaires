#include "PlanetWeatherTags.h"

namespace PlanetWeatherTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weather, "Event.Weather", "Planet weather events.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weather_Forecast, "Event.Weather.Forecast", "A weather event is coming (Payload = definition, Magnitude = hours before it starts).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weather_Started, "Event.Weather.Started", "A weather event begins.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weather_Peak, "Event.Weather.Peak", "A weather event reached full strength.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weather_Ended, "Event.Weather.Ended", "A weather event is over.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weather_Strike, "Event.Weather.Strike", "A lightning strike (Magnitude = strength).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weather_Glitch, "Event.Weather.Glitch", "An interference burst (Magnitude = strength, Name = duration in ms).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Kind, "PlanetWeather.Kind", "Kinds of weather events (declared by the game).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect, "PlanetWeather.Effect", "Weather effect channels (0..1).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Storm, "PlanetWeather.Effect.Storm", "Cloud storm drawn on the planet.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Aurora, "PlanetWeather.Effect.Aurora", "Aurorae at the poles.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Lightning, "PlanetWeather.Effect.Lightning", "Lightning strike rate.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Haze, "PlanetWeather.Effect.Haze", "Colour veil over the planet.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Interference, "PlanetWeather.Effect.Interference", "Electronics interference (screens, radio, lamps).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Darkness, "PlanetWeather.Effect.Darkness", "The sun is hidden.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_SunFlare, "PlanetWeather.Effect.SunFlare", "Harsher, whiter sunlight.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Agitation, "PlanetWeather.Effect.Agitation", "Creatures are restless.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Debris, "PlanetWeather.Effect.Debris", "Debris hitting the hull.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Dread, "PlanetWeather.Effect.Dread", "Unease felt by the player.");
}
