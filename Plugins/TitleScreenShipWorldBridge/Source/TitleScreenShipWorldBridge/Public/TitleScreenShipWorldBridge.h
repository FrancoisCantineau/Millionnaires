#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TitleScreenShipWorldBridge.generated.h"

struct FTitleScreenSave;

/**
 * The title screen on the game's save slot (UMillionnaireSaveManager). Nothing is saved while it is
 * up: the game waiting behind it would replace the one the player came back for.
 */
UCLASS()
class TITLESCREENSHIPWORLDBRIDGE_API UTitleScreenShipWorldBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void DescribeSave(FTitleScreenSave& Save) const;
	void HandleContinue(bool& bHandled) const;
	void HandleNewGame(const FString& LevelName, bool& bHandled) const;
	void HandleQuerySave(FString& OutRefusal) const;
};
