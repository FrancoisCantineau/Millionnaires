#pragma once

#include "CoreMinimal.h"
#include "CrewRosterProvider.h"
#include "Subsystems/WorldSubsystem.h"
#include "DispatchCrewRosterProvider.generated.h"

class UDispatchSubsystem;

/**
 * The Dispatch crew as Player Recovery's roster. Registered in every game world.
 *  - next member: first crew member the Dispatch could send out (Available, healthy enough, not
 *    too scared), the one just fallen excluded; their profile's Playable Pawn Class is spawned;
 *  - taken over: the member counts as out in the field (body hidden in the control room);
 *  - down: the member is Missing (the body lies where it fell);
 *  - recovered (body brought to the infirmary): back, Recovering with low health;
 *  - mission over (Event.Mission.Succeeded / Failed / Aborted): field members come home.
 */
UCLASS()
class DISPATCHPLAYERRECOVERY_API UDispatchCrewRosterProvider : public UWorldSubsystem, public ICrewRosterProvider
{
	GENERATED_BODY()

public:
	/** Health of a crew member whose body was brought back. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Relay", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float RecoveredHealth01 = 0.2f;

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	//~ ICrewRosterProvider
	virtual bool GetNextRelayMember_Implementation(FName ExcludedCrewId, FName& OutCrewId, TSubclassOf<APawn>& OutPawnClass, FText& OutDisplayName) override;
	virtual void NotifyMemberDown_Implementation(FName CrewId, FVector BodyLocation) override;
	virtual void NotifyMemberRecovered_Implementation(FName CrewId) override;
	virtual void NotifyMemberTookOver_Implementation(FName CrewId) override;

private:
	UDispatchSubsystem* GetDispatch() const;
	void ReleaseFieldMembers();

	/** Members the player took over during this world (released when the mission ends). */
	TArray<FName> FieldMembers;
};
