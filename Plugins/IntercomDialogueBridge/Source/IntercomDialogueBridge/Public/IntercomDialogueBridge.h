#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "IntercomDialogueBridge.generated.h"

class UIntercomSubsystem;
class USoundBase;

/**
 * Shows what is said on the intercom consoles as subtitles (UCommsSubtitleSubsystem). Disable this
 * plugin: turn UIntercomSettings::bDebugSubtitles on to read them as debug text.
 */
UCLASS()
class INTERCOMDIALOGUEBRIDGE_API UIntercomDialogueBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleLineSpoken(const FText& CallerName, const FText& Subtitle, USoundBase* Voice);

	TWeakObjectPtr<UIntercomSubsystem> BoundIntercom;
};
