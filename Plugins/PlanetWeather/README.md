# PlanetWeather

Weather on a planet seen from space (or a sky seen from the ground), as data. Events (storms, aurorae,
lightning, eclipses, solar flares, debris showers... whatever your game needs) are forecast ahead,
then ramp in, peak and ramp out on the game clock. While they run they raise **effect channels**
(`PlanetWeather.Effect.*`, 0..1) that the rest of the game reads, and a rig makes them visible.

How it is made visible (the point of the plugin):
- **On the planet**: `APlanetWeatherRig` puts a translucent shell just above the planet mesh (the
  planet's own material is never touched; the shell fits an oblate planet with rings) and drives its
  material every frame: a storm head that swirls and a tail wrapped along its latitude band, lightning
  flashes that light the clouds from inside (mostly seen on the night side), aurorae at both poles,
  a colour veil. The flow uses two cross-faded layers, so the swirl never winds up over time.
- **Through the windows**: the rig dims the sun during `Darkness` (the planet's shadow), makes it
  harsher and whiter during `SunFlare`, and flashes the planet-shine light at each strike.
- **On board**: `UPlanetWeatherInterferenceComponent` on screens / speakers / radios writes an
  `Interference` material parameter, plays a static loop and reacts to glitch bursts. Bridges do
  the rest (lamps, flashlight, creatures, radio, ambience, map).

Make an event: create a `PlanetWeatherEventDefinition` data asset (kind tag, texts, timing in game
hours, effects with amounts, look: tint / aurora / lightning colours, site latitude, storm size and
band wrap, optional `VisualActorClass` for a Niagara effect, announcements), list it in
Project Settings > Game > Planet Weather > Events. Test with `weather.force <name> 0` and `weather.debug 1`.

Shell material parameters (the rig sets the first group, the second is tuning on a material instance):
- set by the rig: `StormAmount`, `StormSize` (rad), `StormBand`, `StormBandWidth` (rad), `StormCenter`,
  `StormColor`, `AuroraAmount`, `AuroraColor`, `HazeAmount`, `HazeColor`, `LightningFlash`,
  `LightningDir`, `LightningColor`, `SunDir` (towards the sun), `SunAmount`, `PoleAxis`, `EmissiveScale`;
- tuning: `CloudScale`, `SwirlTwist`, `FlowRate`, `StormBrightness`, `LightningBrightness`,
  `AuroraLatitude` (|sin latitude|), `AuroraWidth`, `AuroraBrightness`.
Any material can use your own shell instead, as long as it reads the parameters it needs.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/PlanetWeather`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UPlanetWeatherInterferenceComponent` | Makes an actor suffer from the weather: a screen that snows, a speaker that crackles, a terminal that freezes. |

### Actors to place or subclass

| Class | |
|---|---|
| `APlanetWeatherRig` | Makes the weather visible. |

### Data assets to create

| Class | |
|---|---|
| `UPlanetWeatherEventDefinition` | One kind of weather event (a magnetic storm, an eclipse...). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPlanetWeatherSubsystem` | The weather of the planet, for the whole game (survives level changes, saved as global record "PlanetWeather"). |

### Project Settings pages

| Class | |
|---|---|
| `UPlanetWeatherSettings` | Project Settings > Game > Planet Weather. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`PlanetWeather.Status.Calm`, `PlanetWeather.Status.Fading`, `PlanetWeather.Status.Forecast`, `PlanetWeather.Status.Running`

### Gameplay tags it defines

`Event.Weather`, `Event.Weather.Ended`, `Event.Weather.Forecast`, `Event.Weather.Glitch`, `Event.Weather.Peak`, `Event.Weather.Started`, `Event.Weather.Strike`, `PlanetWeather.Effect`, `PlanetWeather.Effect.Agitation`, `PlanetWeather.Effect.Aurora`, `PlanetWeather.Effect.Darkness`, `PlanetWeather.Effect.Debris`, `PlanetWeather.Effect.Dread`, `PlanetWeather.Effect.Haze`, `PlanetWeather.Effect.Interference`, `PlanetWeather.Effect.Lightning`, `PlanetWeather.Effect.Storm`, `PlanetWeather.Effect.SunFlare`, `PlanetWeather.Kind`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Intercom.Broadcast`

### Console commands

`weather.debug`, `weather.force`, `weather.glitch`, `weather.list`, `weather.stop`, `weather.strike`

<!-- END GENERATED -->
