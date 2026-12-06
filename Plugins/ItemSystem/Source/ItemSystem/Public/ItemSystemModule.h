#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

ITEMSYSTEM_API DECLARE_LOG_CATEGORY_EXTERN(LogItemSystem, Log, All);

class FItemSystemModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
};
