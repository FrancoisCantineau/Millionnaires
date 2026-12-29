#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PauseMenuShipWorldBridge.generated.h"

struct FPauseMenuSave;

/** Save and Load of the pause menu, on the game's save slot (UMillionnaireSaveManager). */
UCLASS()
class PAUSEMENUSHIPWORLDBRIDGE_API UPauseMenuShipWorldBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void DescribeSave(FPauseMenuSave& Save) const;
	void HandleSave(bool& bDone);
	void HandleLoad(bool& bDone) const;

	/** The save is written before SaveGame returns: this catches its result. */
	UFUNCTION()
	void HandleGameSaved(const FString& SlotName, bool bSuccess);

	bool bLastSaveWorked = false;
};
