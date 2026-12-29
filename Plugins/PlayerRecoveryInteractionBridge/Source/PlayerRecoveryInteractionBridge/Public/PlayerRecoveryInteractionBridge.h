#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PlayerRecoveryInteractionBridge.generated.h"

/** Gives every downed crew member's body its interactions (UBodyCarryInteractionComponent). */
UCLASS()
class PLAYERRECOVERYINTERACTIONBRIDGE_API UPlayerRecoveryInteractionBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleBodyAdded(AActor* Body, bool bRestored);

	FDelegateHandle BodyHandle;
};
