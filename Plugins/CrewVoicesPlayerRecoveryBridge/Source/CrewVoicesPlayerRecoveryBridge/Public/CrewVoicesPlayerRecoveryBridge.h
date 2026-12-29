#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewVoicesPlayerRecoveryBridge.generated.h"

/**
 * The crew relay and the voices:
 *  - the crew talks to whoever the player controls, and never as them;
 *  - situation "Body.Found" when the player first sees a body within reach of the lamp, "Body.Carried"
 *    when they take it on their shoulders (Subject = the one who fell).
 * The rest of the relay comes from its events (Event.Crew.MemberDown, Relay, MemberRecovered).
 */
UCLASS()
class CREWVOICESPLAYERRECOVERYBRIDGE_API UCrewVoicesPlayerRecoveryBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void LookForBodies();

	/** A body put back by a save was found before, if the player stands next to it. */
	void HandleBodyAdded(AActor* Body, bool bRestored);

	TSet<TWeakObjectPtr<AActor>> FoundBodies;
	TSet<TWeakObjectPtr<AActor>> CarriedBodies;
	FTimerHandle LookTimer;
	FDelegateHandle BodyHandle;
};
