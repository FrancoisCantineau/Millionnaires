#include "Core/PersistentActorComponent.h"
#include "GameFramework/Actor.h"
#include "InventoryComponent.h"
#include "InventorySaveComponent.h"
#include "Modules/ModuleManager.h"

/** Every persistent actor (the player, a body, a companion) gets what saves this feature, without touching its Blueprint. */
class FInventorySaveBridgeModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		Handle = UPersistentActorComponent::OnActorBeginPlay().AddStatic(&FInventorySaveBridgeModule::AddToActor);
	}

	virtual void ShutdownModule() override
	{
		UPersistentActorComponent::OnActorBeginPlay().Remove(Handle);
	}

private:
	static void AddToActor(UPersistentActorComponent& Persistent)
	{
		const AActor* Owner = Persistent.GetOwner();
		if (Owner && Owner->FindComponentByClass<UInventoryComponent>())
		{
			Persistent.FindOrAddToOwner<UInventorySaveComponent>(TEXT("InventorySave"));
		}
	}

	FDelegateHandle Handle;
};

IMPLEMENT_MODULE(FInventorySaveBridgeModule, InventorySaveBridge)
