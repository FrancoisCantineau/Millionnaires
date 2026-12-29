#include "TerminalsOnboardingBridge.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TerminalGuideHandler.h"
#include "TerminalSubsystem.h"

bool UTerminalsOnboardingBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTerminalsOnboardingBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameInstance* GameInstance = InWorld.GetGameInstance();
	if (UTerminalSubsystem* Terminals = GameInstance ? GameInstance->GetSubsystem<UTerminalSubsystem>() : nullptr)
	{
		Handler = NewObject<UTerminalGuideHandler>(Terminals);
		Terminals->RegisterHandler(Handler);
		BoundTerminals = Terminals;
	}
}

void UTerminalsOnboardingBridge::Deinitialize()
{
	if (UTerminalSubsystem* Terminals = BoundTerminals.Get())
	{
		Terminals->UnregisterHandler(Handler);
	}
	Handler = nullptr;
	BoundTerminals.Reset();
	Super::Deinitialize();
}
