#pragma once

#include "CoreMinimal.h"
#include "CrewRosterProvider.h"
#include "Subsystems/WorldSubsystem.h"
#include "DispatchCrewRosterProvider.generated.h"

class UDispatchSubsystem;

/**
 * The Dispatch crew as Player Recovery's roster. Registered in every game world.
 *  - next member: the fittest crew member the Dispatch could send out (Available, healthy enough,
 *    not too scared), the one just fallen excluded; their profile's Playable Pawn Class is spawned,
 *    or the same pawn as the fallen one when it is empty;
 *  - taken over: the member is out in the field for as long as the player controls them;
 *  - down: the member is Missing, last seen in the zone where the body lies;
 *  - recovered (body brought to the infirmary): back, Recovering with low health;
 *  - found by a Dispatch rescue team first: the body leaves the level.
 * The character the player starts with joins the Dispatch when they fall (PlayerProfile setting).
 */
UCLASS()
class DISPATCHPLAYERRECOVERY_API UDispatchCrewRosterProvider : public UWorldSubsystem, public ICrewRosterProvider
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	//~ ICrewRosterProvider
	virtual bool GetNextRelayMember_Implementation(FName ExcludedCrewId, FName& OutCrewId, TSubclassOf<APawn>& OutPawnClass, FText& OutDisplayName) override;
	virtual void NotifyMemberDown_Implementation(FName CrewId, FVector BodyLocation) override;
	virtual void NotifyMemberRecovered_Implementation(FName CrewId) override;
	virtual float GetMemberHealth01_Implementation(FName CrewId) override;
	virtual void NotifyMemberTookOver_Implementation(FName CrewId) override;

private:
	UDispatchSubsystem* GetDispatch() const;
	void ReleaseFieldMember();

	UFUNCTION()
	void HandleAgentChanged(FName AgentId);

	/** Crew member the player controls (None = the one they started with). */
	FName FieldMember;
};
