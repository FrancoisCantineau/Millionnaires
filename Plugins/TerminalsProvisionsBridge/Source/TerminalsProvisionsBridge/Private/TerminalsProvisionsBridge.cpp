#include "TerminalsProvisionsBridge.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TerminalProvisionsHandler.h"
#include "TerminalSubsystem.h"

bool UTerminalsProvisionsBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTerminalsProvisionsBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameInstance* GameInstance = InWorld.GetGameInstance();
	if (UTerminalSubsystem* Terminals = GameInstance ? GameInstance->GetSubsystem<UTerminalSubsystem>() : nullptr)
	{
		Handler = NewObject<UTerminalProvisionsHandler>(Terminals);
		Terminals->RegisterHandler(Handler);
		BoundTerminals = Terminals;
	}
}

void UTerminalsProvisionsBridge::Deinitialize()
{
	if (UTerminalSubsystem* Terminals = BoundTerminals.Get())
	{
		Terminals->UnregisterHandler(Handler);
	}
	Handler = nullptr;
	BoundTerminals.Reset();
	Super::Deinitialize();
}
