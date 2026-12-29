#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewMomentsDialogueBridge.generated.h"

class USoundBase;

/** Subtitles of the scenes at the mess table, the record player, the bunks. */
UCLASS()
class CREWMOMENTSDIALOGUEBRIDGE_API UCrewMomentsDialogueBridge : public UWorldSubsystem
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
