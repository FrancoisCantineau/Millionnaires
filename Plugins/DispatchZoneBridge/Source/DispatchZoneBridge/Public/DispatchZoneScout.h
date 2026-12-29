#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "DispatchZoneScout.generated.h"

/**
 * The player scouts for the crew: walking into a zone nobody knew (a place with a Zone Definition and a
 * Zone Volume) puts it on the map, and the teams can be sent there from then on. Written on the dispatch
 * log (game text DispatchZone.Log.Discovered, {Zone}).
 */
UCLASS()
class DISPATCHZONEBRIDGE_API UDispatchZoneScout : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void CheckPlayerZone();

	FTimerHandle CheckTimer;
	FGameplayTag LastZone;
};
