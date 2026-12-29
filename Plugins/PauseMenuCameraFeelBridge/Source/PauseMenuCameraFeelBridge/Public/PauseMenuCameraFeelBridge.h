#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PauseMenuCameraFeelBridge.generated.h"

class APawn;
class FPauseMenuRows;

/** The player's choice, kept in GameUserSettings.ini. */
UCLASS(Config = GameUserSettings)
class PAUSEMENUCAMERAFEELBRIDGE_API UPauseMenuCameraPreferences : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Config)
	bool bCameraMoves = true;
};

/** Sway of the camera on or off, on every body the player takes. */
UCLASS()
class PAUSEMENUCAMERAFEELBRIDGE_API UPauseMenuCameraFeelBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void Gather(FPauseMenuRows& Rows);
	void HandlePawn(APawn* Pawn);
};
