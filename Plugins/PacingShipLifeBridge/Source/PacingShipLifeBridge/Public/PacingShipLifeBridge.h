#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PacingShipLifeBridge.generated.h"

class UPacingDirectorSubsystem;

/**
 * The living ship <-> pacing: when nothing has happened for too long, the ship plays one of its small
 * events (those its own rules allow now), even in a refuge.
 */
UCLASS()
class PACINGSHIPLIFEBRIDGE_API UPacingShipLifeBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleNudge(int32 Level, bool& bHandled);

	TWeakObjectPtr<UPacingDirectorSubsystem> Director;
	FDelegateHandle NudgeHandle;
};
