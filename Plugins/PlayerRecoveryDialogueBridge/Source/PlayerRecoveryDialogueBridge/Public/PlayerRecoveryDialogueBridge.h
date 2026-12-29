#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PlayerRecoveryDialogueBridge.generated.h"

class ARecoveryPoint;

/** Says the crew relay in the radio subtitles. Texts: game text keys Crew.Relay.* (no voice recorded yet). */
UCLASS()
class PLAYERRECOVERYDIALOGUEBRIDGE_API UPlayerRecoveryDialogueBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleRelayStarted(FName DownCrewId, const FText& DownName, FName NextCrewId, const FText& NextName);

	UFUNCTION()
	void HandleRelay(FName DownCrewId, FName NewCrewId);

	UFUNCTION()
	void HandleBodyRecovered(FName CrewId, const FText& DisplayName, ARecoveryPoint* Point);

	UFUNCTION()
	void HandleNobodyLeft(FName DownCrewId, const FText& DownName);

	void SayAsShip(const FText& Line) const;

	FText LastDownName;
	FText LastNextName;
	/** Turns through the lines of the ones taking over. */
	int32 RelayCount = 0;
};
