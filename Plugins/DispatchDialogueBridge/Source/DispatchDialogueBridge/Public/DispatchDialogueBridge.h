#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "DispatchDialogueBridge.generated.h"

class UDialogueSpeaker;
class UDispatchSubsystem;

/**
 * The dispatch log on the radio (UCommsSubsystem): the player hears the teams out while on a mission of
 * their own. System lines stay on the log. Tuning: Project Settings > Game > Dispatch Voices.
 */
UCLASS()
class DISPATCHDIALOGUEBRIDGE_API UDispatchDialogueBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** "Mara : on y va." said by Mara -> "on y va.": the subtitle already shows the name. */
	static FText WithoutSpeakerName(const FText& Line, const FText& SpeakerName);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleLogEntry(const FDispatchLogEntry& Entry);

	UDialogueSpeaker* FindSpeaker(const UDispatchSubsystem& Dispatch, FName AgentId);

	/** Speakers made for the crew members without an asset. */
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UDialogueSpeaker>> MadeSpeakers;

	double LastChatterTime = -1000.0;
};
