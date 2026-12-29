#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Templates/SubclassOf.h"
#include "CrewRosterProvider.generated.h"

class APawn;

UINTERFACE(MinimalAPI, Blueprintable)
class UCrewRosterProvider : public UInterface
{
	GENERATED_BODY()
};

/**
 * Who can take over when the controlled crew member goes down. Implemented by the game's crew
 * system (Dispatch, through the DispatchPlayerRecovery bridge) and registered with
 * UCrewRelaySubsystem::SetRosterProvider. Without a provider, the fallback roster of
 * Project Settings > Player Recovery is used.
 */
class PLAYERRECOVERY_API ICrewRosterProvider
{
	GENERATED_BODY()

public:
	/**
	 * Next crew member able to take over (not ExcludedCrewId). False = nobody left.
	 * OutPawnClass may stay empty: the pawn class of the one who went down is used again.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Crew Relay")
	bool GetNextRelayMember(FName ExcludedCrewId, FName& OutCrewId, TSubclassOf<APawn>& OutPawnClass, FText& OutDisplayName);

	/** A crew member went down in the field (its body stays where it fell). */
	UFUNCTION(BlueprintNativeEvent, Category = "Crew Relay")
	void NotifyMemberDown(FName CrewId, FVector BodyLocation);

	/** A downed crew member was brought back to a recovery point (infirmary): saved but hurt. */
	UFUNCTION(BlueprintNativeEvent, Category = "Crew Relay")
	void NotifyMemberRecovered(FName CrewId);

	/** Health of a crew member, 0..1 (a hurt one takes over hurt). */
	UFUNCTION(BlueprintNativeEvent, Category = "Crew Relay")
	float GetMemberHealth01(FName CrewId);

	/** The crew member now controlled by the player. */
	UFUNCTION(BlueprintNativeEvent, Category = "Crew Relay")
	void NotifyMemberTookOver(FName CrewId);
};
