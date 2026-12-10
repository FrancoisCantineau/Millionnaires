#include "ZeroGravityShipWorldTags.h"

namespace ZeroGravityShipWorldTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_Gravity, "Incident.Gravity", "The artificial gravity of a zone fails.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_AffectsSystem_Gravity, "Incident.AffectsSystem.Gravity", "The incident makes the zone's gravity unstable (minor) or cuts it (major and worse).");
}
