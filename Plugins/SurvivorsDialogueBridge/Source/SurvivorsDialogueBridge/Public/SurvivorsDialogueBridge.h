#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SurvivorsDialogueBridge.generated.h"

class USoundBase;

/** Subtitles of the survivors the player talks to. Without this plugin they fall back to debug text. */
UCLASS()
class SURVIVORSDIALOGUEBRIDGE_API USurvivorsDialogueBridge : public UWorldSubsystem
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
