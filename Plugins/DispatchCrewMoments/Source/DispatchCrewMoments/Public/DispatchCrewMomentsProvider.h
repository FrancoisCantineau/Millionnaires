#pragma once

#include "CoreMinimal.h"
#include "CrewMomentsTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DispatchCrewMomentsProvider.generated.h"

class UDispatchSubsystem;

/**
 * PROJECT GLUE between Dispatch and CrewMoments: the Dispatch crew is the crew of the moments.
 *  - aboard: members in the ship (Available, Recovering, Resting); Resting = asleep;
 *  - stress: UDispatchSubsystem::AddAgentStress (a moment lowers it);
 *  - stores: the control room stockpile (a shared meal eats rations);
 *  - sleep: UDispatchSubsystem::RestAgent.
 * Disable this plugin and moment spots say nobody is there.
 */
UCLASS()
class DISPATCHCREWMOMENTS_API UDispatchCrewMomentsProvider : public UGameInstanceSubsystem, public ICrewMomentsCrew
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	//~ ICrewMomentsCrew
	virtual TArray<FCrewMomentMember> GetCrewAboard() const override;
	virtual void ChangeStress(FName MemberId, float Delta01) override;
	virtual float GetStock(FGameplayTag Resource) const override;
	virtual bool TakeStock(FGameplayTag Resource, float Amount) override;
	virtual bool SendToRest(FName MemberId, float Hours) override;

private:
	UDispatchSubsystem* GetDispatch() const;
};
