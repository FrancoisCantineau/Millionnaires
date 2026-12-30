#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CombatSaveGuard.generated.h"

/** No save while the player is dying: the file would hold a game that is lost. An autosave tries again later. */
UCLASS()
class COMBATSAVEBRIDGE_API UCombatSaveGuard : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void HandleQuery(FString& OutRefusal) const;

	FDelegateHandle QueryHandle;
};
