#include "StoryTerminalsBridge.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TerminalStoryHandler.h"
#include "TerminalSubsystem.h"

bool UStoryTerminalsBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UStoryTerminalsBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameInstance* GameInstance = InWorld.GetGameInstance();
	UTerminalSubsystem* Terminals = GameInstance ? GameInstance->GetSubsystem<UTerminalSubsystem>() : nullptr;
	if (!Terminals)
	{
		return;
	}
	Handlers.Add(NewObject<UTerminalStoryHandler>(Terminals));
	for (UTerminalCommandHandler* Handler : Handlers)
	{
		Terminals->RegisterHandler(Handler);
	}
	BoundTerminals = Terminals;
}

void UStoryTerminalsBridge::Deinitialize()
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
