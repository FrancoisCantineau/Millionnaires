#include "TerminalsHydroponicsBridge.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TerminalHydroponicsHandler.h"
#include "TerminalSubsystem.h"

bool UTerminalsHydroponicsBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTerminalsHydroponicsBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameInstance* GameInstance = InWorld.GetGameInstance();
	if (UTerminalSubsystem* Terminals = GameInstance ? GameInstance->GetSubsystem<UTerminalSubsystem>() : nullptr)
	{
		Handler = NewObject<UTerminalHydroponicsHandler>(Terminals);
		Terminals->RegisterHandler(Handler);
		BoundTerminals = Terminals;
	}
}

void UTerminalsHydroponicsBridge::Deinitialize()
{
	if (UTerminalSubsystem* Terminals = BoundTerminals.Get())
	{
		Terminals->UnregisterHandler(Handler);
	}
	Handler = nullptr;
	BoundTerminals.Reset();
	Super::Deinitialize();
}
