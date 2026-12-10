#include "Weapons/Interfaces/WeaponAmmoSourceInterface.h"

#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"

UObject* IWeaponAmmoSourceInterface::FindSource(AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}
	if (Actor->Implements<UWeaponAmmoSourceInterface>())
	{
		return Actor;
	}
	for (UActorComponent* Component : Actor->GetComponents())
	{
		if (Component && Component->Implements<UWeaponAmmoSourceInterface>())
		{
			return Component;
		}
	}
	return nullptr;
}
