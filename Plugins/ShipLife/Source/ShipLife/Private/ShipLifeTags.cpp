#include "ShipLifeTags.h"

namespace ShipLifeTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_ShipLife_Triggered, "Event.ShipLife.Triggered", "A ship life event played (Payload = definition).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Document_Read, "Event.Document.Read", "A document or audio log was opened (Name = document id, AdditionalTags = what it teaches).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(ShipLife_Marker, "ShipLife.Marker", "Kinds of ship life markers.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(ShipLife_Marker_Phone, "ShipLife.Marker.Phone", "A phone or intercom handset.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(ShipLife_Marker_Elevator, "ShipLife.Marker.Elevator", "An elevator landing.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(ShipLife_Marker_Vent, "ShipLife.Marker.Vent", "A vent or duct opening.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(ShipLife_Marker_Hull, "ShipLife.Marker.Hull", "Against the hull (impacts, creaks).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(ShipLife_Marker_Pipe, "ShipLife.Marker.Pipe", "Pipes (steam, knocking).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(ShipLife_Marker_Cabin, "ShipLife.Marker.Cabin", "Inside an empty cabin (TV, shower, music box).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(ShipLife_Marker_Screen, "ShipLife.Marker.Screen", "A screen or terminal.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(ShipLife_Marker_Music, "ShipLife.Marker.Music", "A piano, jukebox, gramophone.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(ShipLife_State, "ShipLife.State", "State tags set by ship life events.");
}
