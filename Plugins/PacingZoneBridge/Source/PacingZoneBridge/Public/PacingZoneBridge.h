#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "PacingZoneBridge.generated.h"

class UPacingDirectorSubsystem;

/**
 * Zones <-> pacing: the Zone Volumes tell when the player is in a refuge. There, too long a silence never
 * brings a scare nor bolder creatures: only the small life of the ship.
 * Tuning in DefaultGame.ini, section [/Script/PacingZoneBridge.PacingZoneBridge].
 */
UCLASS(Config = Game)
class PACINGZONEBRIDGE_API UPacingZoneBridge : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Child zones included. */
	UPROPERTY(Config)
	FGameplayTagContainer RefugeZones;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	TWeakObjectPtr<UPacingDirectorSubsystem> Director;
	float CheckLeft = 0.f;
};
