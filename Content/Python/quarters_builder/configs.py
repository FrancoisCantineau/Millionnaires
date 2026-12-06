"""Lamp configuration assets for the crew quarters (ULightConfigAsset, see ShipWorld LightConfigStruct.h).

Created by duplicating the project's existing configs, then tuned. Re-running updates them in place.
"""
import unreal

from . import kit

SRC = "/Game/30-Game_Settings/Data/ProceduralMap/Lights/"
DST = "/Game/30-Game_Settings/Data/ProceduralMap/Lights/Quarters/"

eal = unreal.EditorAssetLibrary


def _get(name, source):
    path = DST + name
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    asset = eal.duplicate_asset(SRC + source, path)
    if asset is None:
        kit.log("Could not create %s" % path)
    return asset


def _apply(asset, flicker=None, emergency=None, sound=None):
    cfg = asset.get_editor_property("light_config")
    if sound is not None:
        snd = cfg.get_editor_property("sound")
        snd.set_editor_property("sound_enabled", bool(sound))
        cfg.set_editor_property("sound", snd)
    fl = cfg.get_editor_property("flicker")
    em = cfg.get_editor_property("emergency_settings")
    for k, v in (flicker or {}).items():
        fl.set_editor_property(k, v)
    for k, v in (emergency or {}).items():
        em.set_editor_property(k, v)
    cfg.set_editor_property("flicker", fl)
    cfg.set_editor_property("emergency_settings", em)
    asset.set_editor_property("light_config", cfg)
    eal.save_loaded_asset(asset, False)
    return asset


def ensure():
    """Returns dict role -> ULightConfigAsset."""
    out = {}
    out["steady"] = _apply(_get("DA_Q_Steady", "DA_LightFlickering1"),
                           flicker={"should_flicker": False},
                           emergency={"is_emergency_light": False, "should_pulse": False}, sound=False)
    out["flicker"] = _apply(_get("DA_Q_Flicker", "DA_LightFlickering"),
                            flicker={"should_flicker": True, "flicker_chance": 0.35, "flicker_duration": 0.12,
                                     "flicker_intensity_min": 0.05, "flicker_min_intensity_ratio": 0.0},
                            emergency={"is_emergency_light": False, "should_pulse": False})
    out["emergency"] = _apply(_get("DA_Q_Emergency", "DA_LightEmergency"),
                              flicker={"should_flicker": False},
                              emergency={"is_emergency_light": True, "emergency_color": unreal.LinearColor(1.0, 0.02, 0.0, 1.0),
                                         "emergency_intensity": 75.0, "should_pulse": True, "pulse_speed": 0.6,
                                         "pulse_min_intensity_ratio": 0.35, "pulse_max_intensity_ratio": 1.0})
    # Stairwell: dim amber service light on its own circuit, turns pulsing red in a power cut.
    out["stairs"] = _apply(_get("DA_Q_Stairs", "DA_LightEmergency"),
                           flicker={"should_flicker": False},
                           emergency={"is_emergency_light": True, "emergency_color": unreal.LinearColor(1.0, 0.03, 0.0, 1.0),
                                      "emergency_intensity": 70.0, "should_pulse": True, "pulse_speed": 0.5,
                                      "pulse_min_intensity_ratio": 0.5, "pulse_max_intensity_ratio": 1.0})
    # Starlight on the planet outside the observation lounge: an "emergency" lamp whose emergency
    # state is the same white light, so power cuts on board never darken the sky.
    out["sky"] = _apply(_get("DA_Q_Starlight", "DA_LightEmergency"),
                        flicker={"should_flicker": False},
                        emergency={"is_emergency_light": True, "emergency_color": unreal.LinearColor(1.0, 0.93, 0.85, 1.0),
                                   "emergency_intensity": 3.5e8, "should_pulse": False}, sound=False)
    return out
