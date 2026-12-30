#include "GameplayCoreModule.h"

#include "Text/GameTextSettings.h"

void FGameplayCoreModule::StartupModule()
{
	GameText::RegisterTables();
}

void FGameplayCoreModule::ShutdownModule()
{
	GameText::UnregisterTables();
}

IMPLEMENT_MODULE(FGameplayCoreModule, GameplayCore)
