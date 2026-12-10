#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CrewRelayStart.generated.h"

class UArrowComponent;
class UBillboardComponent;

/**
 * Where the next crew member starts when the controlled one goes down (the control room door).
 * Highest Priority among enabled starts wins. Without any, a player start is used.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Crew Relay Start"))
class PLAYERRECOVERY_API ACrewRelayStart : public AActor
{
	GENERATED_BODY()

public:
	ACrewRelayStart();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew Relay")
	bool bEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew Relay")
	int32 Priority = 0;

	static ACrewRelayStart* FindBest(const UObject* WorldContext);

protected:
#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UArrowComponent> Arrow;

	UPROPERTY()
	TObjectPtr<UBillboardComponent> Sprite;
#endif
};
