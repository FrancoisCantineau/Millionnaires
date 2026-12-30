#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AccessibilitySoundBridge.generated.h"

/** Tells the sounds written on screen what Sound Reactions plays: only what is really heard, where it is heard. */
UCLASS()
class ACCESSIBILITYSOUNDBRIDGE_API UAccessibilitySoundBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void HandleSound(FName Id, const AActor* Source, const FVector& Location, bool bPlaced);
};
