#include "ShipWorldSettings.h"

UShipWorldSettings::UShipWorldSettings()
{
	CategoryName = TEXT("Game");
	SectionName = TEXT("Ship World");
}

const FShipZoneInfo* UShipWorldSettings::FindZone(const FGameplayTag& Zone) const
{
	for (FGameplayTag Tag = Zone; Tag.IsValid(); Tag = Tag.RequestDirectParent())
	{
		for (const FShipZoneInfo& Info : Zones)
		{
			if (Info.Zone == Tag)
			{
				return &Info;
			}
		}
	}
	return nullptr;
}
