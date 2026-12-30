#pragma once

#include "CoreMinimal.h"
#include "CrewVoicesTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CrewVoicesDispatchBridge.generated.h"

class UCrewVoicesSubsystem;
class UDispatchSubsystem;
struct FDispatchLineRequest;

/**
 * The Dispatch crew as the cast of the crew voices: those in the ship and awake are at the microphone,
 * their stress is their mood. The radio lines of the teams (UDispatchRadioLines) are asked to the book
 * first, situation "Dispatch.<list>" (Dispatch.Departure...): the Dispatch's own line is the fallback.
 */
UCLASS()
class CREWVOICESDISPATCHBRIDGE_API UCrewVoicesDispatchBridge : public UGameInstanceSubsystem, public ICrewVoicesCast
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	//~ ICrewVoicesCast
	virtual TArray<FCrewVoiceMember> GetCrewCast() const override;

private:
	bool WordLine(FDispatchLineRequest& Request);

	UPROPERTY(Transient)
	TObjectPtr<UCrewVoicesSubsystem> Voices;

	UPROPERTY(Transient)
	TObjectPtr<UDispatchSubsystem> Dispatch;
};
