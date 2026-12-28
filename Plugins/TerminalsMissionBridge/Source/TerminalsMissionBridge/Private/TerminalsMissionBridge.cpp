#include "TerminalsMissionBridge.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TerminalMissionHandler.h"
#include "TerminalSubsystem.h"

bool UTerminalsMissionBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTerminalsMissionBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameInstance* GameInstance = InWorld.GetGameInstance();
	UTerminalSubsystem* Terminals = GameInstance ? GameInstance->GetSubsystem<UTerminalSubsystem>() : nullptr;
	if (!Terminals)
	{
		return;
	}
	Handlers.Add(NewObject<UTerminalMissionHandler>(Terminals));
	for (UTerminalCommandHandler* Handler : Handlers)
	{
		Terminals->RegisterHandler(Handler);
	}
	BoundTerminals = Terminals;
}

void UTerminalsMissionBridge::Deinitialize()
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
