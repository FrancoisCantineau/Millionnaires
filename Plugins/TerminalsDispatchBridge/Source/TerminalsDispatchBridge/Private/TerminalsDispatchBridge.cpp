#include "TerminalsDispatchBridge.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TerminalDispatchHandler.h"
#include "TerminalSubsystem.h"

bool UTerminalsDispatchBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTerminalsDispatchBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameInstance* GameInstance = InWorld.GetGameInstance();
	UTerminalSubsystem* Terminals = GameInstance ? GameInstance->GetSubsystem<UTerminalSubsystem>() : nullptr;
	if (!Terminals)
	{
		return;
	}
	Handlers.Add(NewObject<UTerminalDispatchHandler>(Terminals));
	for (UTerminalCommandHandler* Handler : Handlers)
	{
		Terminals->RegisterHandler(Handler);
	}
	BoundTerminals = Terminals;
}

void UTerminalsDispatchBridge::Deinitialize()
{
	if (UTerminalSubsystem* Terminals = BoundTerminals.Get())
	{
		for (UTerminalCommandHandler* Handler : Handlers)
		{
			Terminals->UnregisterHandler(Handler);
		}
	}
	Handlers.Reset();
	BoundTerminals.Reset();
	Super::Deinitialize();
}
