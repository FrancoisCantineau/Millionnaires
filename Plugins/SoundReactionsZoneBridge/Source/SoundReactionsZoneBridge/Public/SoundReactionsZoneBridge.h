#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SoundReactionsZoneBridge.generated.h"

/** Sound Reactions asks the zone volumes which area the listener is in (reverb, default floor). */
UCLASS()
class SOUNDREACTIONSZONEBRIDGE_API USoundReactionsZoneBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
};
