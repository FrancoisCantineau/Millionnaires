#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewRescueDialogueBridge.generated.h"

class USoundBase;

/** Subtitles of the lost crewmates close enough to be heard. Their relayed calls are the business of the intercom. */
UCLASS()
class CREWRESCUEDIALOGUEBRIDGE_API UCrewRescueDialogueBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleLine(const FText& Speaker, const FText& Text, USoundBase* Voice, const AActor* Where);
};
