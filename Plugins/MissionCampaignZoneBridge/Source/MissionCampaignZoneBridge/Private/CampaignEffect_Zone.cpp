#include "CampaignEffect_Zone.h"

#include "Engine/World.h"
#include "ZoneResourceSubsystem.h"

void UCampaignEffect_ZoneStock::Apply(UWorld& InWorld) const
{
	UZoneResourceSubsystem* Zones = UZoneResourceSubsystem::Get(&InWorld);
	if (!Zones || !Zone.IsValid() || !Resource.IsValid())
	{
		return;
	}
	if (LostShare > 0.f)
	{
		Zones->TakeResource(Zone, Resource, Zones->GetStock(Zone, Resource) * FMath::Min(LostShare, 1.f));
	}
	if (AddedUnits > 0.f)
	{
		Zones->AddResource(Zone, Resource, AddedUnits);
	}
}

void UCampaignEffect_ZoneDanger::Apply(UWorld& InWorld) const
{
	UZoneResourceSubsystem* Zones = UZoneResourceSubsystem::Get(&InWorld);
	if (!Zones || !Zone.IsValid())
	{
		return;
	}
	if (!FMath::IsNearlyZero(DangerDelta))
	{
		Zones->AddDangerModifier(Zone, TEXT("MissionCampaign"), DangerDelta, -0.5f, 0.5f);
	}
	if (bMakeKnown)
	{
		Zones->MarkZoneKnown(Zone);
	}
}
