#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "Subsystems/WorldSubsystem.h"
#include "PlayerRecoverySaveBridge.generated.h"

/**
 * Saves the crew relay (UCrewRelaySubsystem) with SaveFramework:
 *  - global record "CrewRelay": the controlled crew member and the bodies of every level, carried
 *    over from one level to the next;
 *  - each body gets its own "Actor.Crew.<id>" record (UPersistentActorComponent), so that what it
 *    carries is saved with it, and the next crew member takes the "Actor.Player" one.
 */
UCLASS()
class PLAYERRECOVERYSAVEBRIDGE_API UPlayerRecoverySaveBridge : public UWorldSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleBodyAdded(AActor* Body, bool bRestored);
	void HandleWorldTearDown(UWorld* World);

	FDelegateHandle BodyHandle;
	FDelegateHandle TearDownHandle;
};
