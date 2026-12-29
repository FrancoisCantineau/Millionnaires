#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "Dispatch/Core/DispatchServices.h"
#include "DispatchFieldMission.h"
#include "Engine/TimerHandle.h"
#include "MissionRunSubsystem.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "DispatchMissionBridge.generated.h"

class UDispatchMissionBridge;
class UDispatchSubsystem;

/** Answers the Dispatch when the player wants to do an offer in person. */
UCLASS()
class DISPATCHMISSIONBRIDGE_API UDispatchFieldService : public UDispatchPlayerService
{
	GENERATED_BODY()

public:
	virtual bool CanTakeOffer_Implementation(const FDispatchMissionOffer& Offer, FText& OutReason) override;
	virtual bool TakeOffer_Implementation(const FDispatchMissionOffer& Offer, FText& OutMessage) override;

	TWeakObjectPtr<UDispatchMissionBridge> Bridge;
};

/**
 * One problem, two ways (Project Settings > Game > Dispatch and Missions):
 *  - Same problem: the repair a team can do and the mission the player can do are linked by kind of
 *    incident and zone. Sending the team sets the player's mission aside, with a note on the board saying
 *    who is on it. A team that comes back without fixing it gives the mission back. If the player fixes
 *    it first, the team turns around: the job is done.
 *  - In person: the player can take a supply run (get there, bring units back, put them in the stores) or
 *    a scouting offer (get there). The offer leaves the board, the mission runs like any other: no
 *    countdown. Repairs without a player mission, rescues and purges stay jobs for a team.
 * Disable this plugin and both sides ignore each other.
 */
UCLASS()
class DISPATCHMISSIONBRIDGE_API UDispatchMissionBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	bool CanTakeOffer(const FDispatchMissionOffer& Offer, FText& OutReason) const;
	bool TakeOffer(const FDispatchMissionOffer& Offer, FText& OutMessage);

	/** The running field mission, for a save. False if none runs. */
	bool GetSaveData(FDispatchFieldSaveData& OutData) const;
	void RestoreSaveData(const FDispatchFieldSaveData& Data);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleOfferAccepted(const FGuid& OfferId, const FGuid& MissionId);

	UFUNCTION()
	void HandleTeamBack(const FDispatchMissionReport& Report);

	UFUNCTION()
	void HandleMissionStateChanged(UMissionDefinition* Mission, EMissionRunState NewState);

	UFUNCTION()
	void HandlePlayerDeposited(FGameplayTag Resource, float Amount);

	/** Regular check: who is on what, and where the player stands. */
	void Refresh();

	/** The player's mission for the problem a team mission fixes in Zone, null if there is none on the board. */
	UMissionDefinition* FindSameProblem(const UDispatchMissionDefinition* TeamMission, const FGameplayTag& Zone) const;
	static bool IsSameProblem(const UDispatchMissionDefinition* TeamMission, const FGameplayTag& Zone, const UMissionDefinition* Mission);
	/** Team missions under way on the problem of Mission. */
	TArray<FGuid> FindTeamsOn(const UMissionDefinition* Mission) const;

	/** The field mission under way, null if none. */
	UDispatchFieldMission* GetFieldMission() const;
	bool IsFieldJob(const FDispatchMissionOffer& Offer) const;

	UMissionRunSubsystem* GetMissions() const;

	UPROPERTY(Transient)
	TObjectPtr<UDispatchFieldService> Service;

	FTimerHandle RefreshTimer;
};

/** Saves the field mission under way (global record "DispatchField"): it is not an asset, so the missions'
 *  own record cannot find it again. */
UCLASS()
class DISPATCHMISSIONBRIDGE_API UDispatchFieldSave : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	UDispatchMissionBridge* GetBridge() const;
};
