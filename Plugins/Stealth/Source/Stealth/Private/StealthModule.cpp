#include "Core/PersistentActorComponent.h"
#include "GameFramework/Character.h"
#include "Modules/ModuleManager.h"
#include "StealthComponent.h"

/** A saved character gets its stealth component before its state is restored: what it carries comes back. */
class FStealthModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		Handle = UPersistentActorComponent::OnActorBeginPlay().AddStatic(&FStealthModule::AddToActor);
	}

	virtual void ShutdownModule() override
	{
		UPersistentActorComponent::OnActorBeginPlay().Remove(Handle);
	}

private:
	static void AddToActor(UPersistentActorComponent& Persistent)
	{
		if (Cast<ACharacter>(Persistent.GetOwner()))
		{
			Persistent.FindOrAddToOwner<UStealthComponent>(UStealthComponent::DefaultName);
		}
	}

	FDelegateHandle Handle;
};

IMPLEMENT_MODULE(FStealthModule, Stealth)
