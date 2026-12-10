#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "RemoteOperationCreatureBridge.generated.h"

/**
 * PROJECT GLUE between RemoteOperation and CreatureAI: a creature within ContactRadius of a
 * machine being driven damages it (DamagePerSecond), so crawling into a creature's lair with
 * the drone can end with a dead feed. Tune in DefaultGame.ini, section
 * [/Script/RemoteOperationCreatureBridge.RemoteOperationCreatureBridge].
 */
UCLASS(Config = Game)
class REMOTEOPERATIONCREATUREBRIDGE_API URemoteOperationCreatureBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Distance between a creature and a driven machine for the machine to be hit (cm). */
	UPROPERTY(Config)
	float ContactRadius = 130.0f;

	/** Integrity lost per second in contact. */
	UPROPERTY(Config)
	float DamagePerSecond = 15.0f;

	/** Also hits machines nobody drives (left behind in a lair). */
	UPROPERTY(Config)
	bool bHitIdleMachines = false;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Check();

	FTimerHandle Timer;
	static constexpr float Interval = 0.25f;
};
