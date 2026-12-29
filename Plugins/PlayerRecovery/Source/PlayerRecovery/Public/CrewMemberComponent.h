#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CrewMemberComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCrewMemberStateChanged);

/**
 * Identity of a playable crew member (on each crew pawn Blueprint). The crew relay sets CrewId on
 * the pawn it spawns; a pawn without the component gets one. A downed member's body stays in the
 * level: it can be looted and carried (UBodyCarrierComponent) back to a recovery point.
 */
UCLASS(ClassGroup = (Player), meta = (BlueprintSpawnableComponent, DisplayName = "Crew Member"))
class PLAYERRECOVERY_API UCrewMemberComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCrewMemberComponent();

	/** Same id as the crew system (Dispatch agent id). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	FName CrewId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	FText DisplayName;

	UFUNCTION(BlueprintPure, Category = "Crew")
	bool IsDown() const { return bIsDown; }

	UFUNCTION(BlueprintPure, Category = "Crew")
	bool IsBeingCarried() const { return bIsBeingCarried; }

	/** Went down: the body waits in the level. */
	UPROPERTY(BlueprintAssignable, Category = "Crew")
	FOnCrewMemberStateChanged OnDown;

	/** Brought back to a recovery point. */
	UPROPERTY(BlueprintAssignable, Category = "Crew")
	FOnCrewMemberStateChanged OnRecovered;

	static UCrewMemberComponent* Find(const AActor* Actor);

	/**
	 * Where the body really is: with its carrier, else where the ragdoll came to rest (it drifts
	 * away from the actor's root), else the actor.
	 */
	UFUNCTION(BlueprintPure, Category = "Crew")
	FVector GetBodyLocation() const;

	UFUNCTION(BlueprintPure, Category = "Crew")
	AActor* GetCarrier() const { return Carrier.Get(); }

	// Called by UCrewRelaySubsystem / UBodyCarrierComponent.
	void MarkDown();
	void MarkRecovered();
	void SetCarrier(AActor* NewCarrier);

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Crew")
	bool bIsDown = false;

	bool bIsBeingCarried = false;
	TWeakObjectPtr<AActor> Carrier;
};
