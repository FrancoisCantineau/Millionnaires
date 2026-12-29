#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "PlayerRecoveryMissionBridge.generated.h"

class UCrewMemberComponent;
class UMissionRunSubsystem;
struct FMissionReturnHold;

/** Project Settings > Game > Repair Log. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Repair Log"))
class PLAYERRECOVERYMISSIONBRIDGE_API URepairLogSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Falling on the way back leaves the repair log on the body: the next one fetches it, then comes back.
	 *  Off = the mission succeeds as soon as the next one is in the control room. */
	UPROPERTY(Config, EditAnywhere, Category = "Repair Log")
	bool bLogStaysOnBody = true;

	/** How close to the body the player takes the log (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Repair Log", meta = (ClampMin = "100"))
	float FetchDistance = 250.f;

	/** The ship does without the log after this long (played seconds): the body may be out of reach. */
	UPROPERTY(Config, EditAnywhere, Category = "Repair Log", meta = (ClampMin = "10"))
	float GiveUpSeconds = 900.f;
};

/**
 * The player fell with the repair done: the repair log stays on the body (UMissionRunSubsystem::SetReturnHolder,
 * the holder is the crew id) until the next one goes near it, the body is gone, or the ship gives up.
 */
UCLASS()
class PLAYERRECOVERYMISSIONBRIDGE_API UPlayerRecoveryMissionBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleBodyAdded(AActor* Body, bool bRestored);
	bool DescribeHold(FName Holder, FMissionReturnHold& OutHold) const;
	void CheckLog();
	/** The body of a downed crew member, null once saved or gone. */
	const UCrewMemberComponent* FindDowned(FName CrewId) const;
	UMissionRunSubsystem* GetMissions() const;
	void Say(UMissionRunSubsystem& Missions, const FText& Line) const;

	FDelegateHandle BodyHandle;
	FTimerHandle CheckTimer;

	/** Whose log is waited for, since when, and since when their body is not found. */
	FName Waiting;
	float WaitedSeconds = 0.f;
	float MissingSeconds = 0.f;
	bool bAnnounced = false;
};
