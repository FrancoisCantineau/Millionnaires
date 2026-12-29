#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PauseMenuPlayerHUDBridge.generated.h"

class FPauseMenuRows;

/** The HUD in the options; the keys that show all of it, in the list of keys. */
UCLASS()
class PAUSEMENUPLAYERHUDBRIDGE_API UPauseMenuPlayerHUDBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void Gather(FPauseMenuRows& Rows);

	/** Names given to the keys of the HUD in the list. */
	TArray<FName> CheckKeyIds;
};
