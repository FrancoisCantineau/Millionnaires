#include "AttributesSaveComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Core/PersistentActorComponent.h"
#include "GameFramework/Actor.h"
#include "Modules/ModuleManager.h"

/** Every persistent actor (the player, a body, a companion) gets what saves this feature, without touching its Blueprint. */
class FCombatSaveBridgeModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		Handle = UPersistentActorComponent::OnActorBeginPlay().AddStatic(&FCombatSaveBridgeModule::AddToActor);
	}

	virtual void ShutdownModule() override
	{
		UPersistentActorComponent::OnActorBeginPlay().Remove(Handle);
	}

private:
	static void AddToActor(UPersistentActorComponent& Persistent)
	{
		if (UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Persistent.GetOwner()))
		{
			Persistent.FindOrAddToOwner<UAttributesSaveComponent>(TEXT("AttributesSave"));
		}
	}

	FDelegateHandle Handle;
};

IMPLEMENT_MODULE(FCombatSaveBridgeModule, CombatSaveBridge)
