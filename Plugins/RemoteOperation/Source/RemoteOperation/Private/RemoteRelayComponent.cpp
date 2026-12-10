#include "RemoteRelayComponent.h"

#include "RemoteOperationSubsystem.h"

void URemoteRelayComponent::BeginPlay()
{
	Super::BeginPlay();
	if (URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(this))
	{
		Subsystem->RegisterRelay(this);
	}
}

void URemoteRelayComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(this))
	{
		Subsystem->UnregisterRelay(this);
	}
	Super::EndPlay(EndPlayReason);
}
