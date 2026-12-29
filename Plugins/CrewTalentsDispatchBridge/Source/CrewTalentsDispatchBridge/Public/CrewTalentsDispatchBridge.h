#pragma once

#include "CoreMinimal.h"
#include "Dispatch/Core/DispatchServices.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewTalentsDispatchBridge.generated.h"

class UCrewTalentsSubsystem;
class UDispatchSubsystem;
struct FCrewTalent;

/** Project Settings > Game > Crew Talents: Dispatch. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Crew Talents: Dispatch"))
class CREWTALENTSDISPATCHBRIDGE_API UCrewTalentsDispatchSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Bond gained by each pair that comes back from a success (a partial one gives half). */
	UPROPERTY(Config, EditAnywhere, Category = "Bonds", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BondOnSuccess = 0.08f;

	/** Bond lost by each pair that comes back from a failure. */
	UPROPERTY(Config, EditAnywhere, Category = "Bonds", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BondLossOnFailure = 0.05f;

	/** Stress of someone whose best friend does not come back, on top of what everybody feels (scaled by the bond). */
	UPROPERTY(Config, EditAnywhere, Category = "Bonds", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GriefStress01 = 0.15f;

	/** Health lost in one mission that leaves an injury. */
	UPROPERTY(Config, EditAnywhere, Category = "Injuries", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InjuryFromHealthLost01 = 0.3f;
};

/** Answers the questions of the Dispatch about its crew with their talents. */
UCLASS()
class CREWTALENTSDISPATCHBRIDGE_API UCrewTalentsDispatchService : public UDispatchCrewService
{
	GENERATED_BODY()

public:
	virtual void GetChanceTerms_Implementation(const UDispatchMissionDefinition* Definition, const FDispatchMissionTarget& Target, const TArray<FName>& AgentIds, TArray<FDispatchChanceTerm>& OutTerms) override;
	virtual float GetDurationMultiplier_Implementation(const FDispatchActiveMission& Mission, EDispatchMissionState Stage) override;
	virtual float GetDamageMultiplier_Implementation(FName AgentId) override;
	virtual float GetStressMultiplier_Implementation(FName AgentId) override;
	virtual float GetCarryMultiplier_Implementation(FName AgentId) override;
	virtual void DescribeAgent_Implementation(FName AgentId, const UDispatchMissionDefinition* Definition, const FDispatchMissionTarget& Target, const TArray<FName>& Team, FText& OutTitle, TArray<FDispatchAgentTrait>& OutTraits) override;

private:
	UCrewTalentsSubsystem* GetTalents() const;
	static FGameplayTagContainer GetContext(const UDispatchMissionDefinition* Definition, const FDispatchMissionTarget& Target);
	/** Stat of an agent where they are now, with the others of their team. */
	float GetStatNow(FName AgentId, const FGameplayTag& Stat) const;
};

/**
 * PROJECT GLUE between CrewTalents and Dispatch: installs the service above, gives experience, bonds and
 * injuries after each mission, heals injuries with the time of the Dispatch, and tells the talents how
 * tired and afraid the member played by the player is.
 * Lines on the radio log: game texts CrewTalentsDispatch.Log.*.
 * Disable this plugin: every member is their skills and nothing more.
 */
UCLASS()
class CREWTALENTSDISPATCHBRIDGE_API UCrewTalentsDispatchBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleMissionFinished(const FDispatchMissionReport& Report);

	UFUNCTION()
	void HandleRestored();

	void HandleLevelUp(FName MemberId, int32 Level);
	void HandleInjured(FName MemberId, const FCrewTalent& Injury);
	void Refresh();

	UPROPERTY(Transient)
	TObjectPtr<UCrewTalentsDispatchService> Service;

	FDelegateHandle LevelHandle;
	FDelegateHandle InjuryHandle;
	FTimerHandle RefreshTimer;
	/** Dispatch time already given to the injuries. */
	double LastSeconds = 0.0;
};
