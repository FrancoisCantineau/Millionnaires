#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PacingCombatBridge.generated.h"

class UPacingDirectorSubsystem;

/**
 * Health <-> pacing: under WoundedRatio the player is under strain, all the more as health goes down:
 * longer calms, fewer things at once.
 * Tuning in DefaultGame.ini, section [/Script/PacingCombatBridge.PacingCombatBridge].
 */
UCLASS(Config = Game)
class PACINGCOMBATBRIDGE_API UPacingCombatBridge : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Health (0..1) under which it starts to count. */
	UPROPERTY(Config)
	float WoundedRatio = 0.6f;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	TWeakObjectPtr<UPacingDirectorSubsystem> Director;
	float CheckLeft = 0.f;
};
