#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UpgradeReceiverComponent.generated.h"

/**
 * Put it on the characters whose gear should be upgraded (the player, the crew members you take
 * over). While it lives, every upgrade installed is applied to the actor's gear by the extensions
 * (flashlight, weapons...). Without it the actor's gear stays as authored.
 */
UCLASS(ClassGroup = (Upgrades), meta = (BlueprintSpawnableComponent))
class UPGRADES_API UUpgradeReceiverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UUpgradeReceiverComponent();

	/** Applies the upgrades again (call it after giving new gear from Blueprint). */
	UFUNCTION(BlueprintCallable, Category = "Upgrades")
	void Reapply();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ApplyDeferred();
};
