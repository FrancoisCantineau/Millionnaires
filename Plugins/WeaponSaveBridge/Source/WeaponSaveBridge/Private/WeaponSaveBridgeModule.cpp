#include "Core/PersistentActorComponent.h"
#include "GameFramework/Actor.h"
#include "Modules/ModuleManager.h"
#include "WeaponSaveComponent.h"
#include "Weapons/Components/WeaponsManagerComponent.h"

/** Every persistent actor (the player, a body, a companion) gets what saves this feature, without touching its Blueprint. */
class FWeaponSaveBridgeModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		Handle = UPersistentActorComponent::OnActorBeginPlay().AddStatic(&FWeaponSaveBridgeModule::AddToActor);
	}

	virtual void ShutdownModule() override
	{
		UPersistentActorComponent::OnActorBeginPlay().Remove(Handle);
	}

private:
	static void AddToActor(UPersistentActorComponent& Persistent)
	{
		const AActor* Owner = Persistent.GetOwner();
		if (Owner && Owner->FindComponentByClass<UWeaponsManagerComponent>())
		{
			Persistent.FindOrAddToOwner<UWeaponSaveComponent>(TEXT("WeaponSave"));
		}
	}

	FDelegateHandle Handle;
};

IMPLEMENT_MODULE(FWeaponSaveBridgeModule, WeaponSaveBridge)
