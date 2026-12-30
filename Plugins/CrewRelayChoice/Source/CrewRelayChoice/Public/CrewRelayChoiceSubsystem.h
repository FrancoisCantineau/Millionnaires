#pragma once

#include "CoreMinimal.h"
#include "CrewRosterProvider.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewRelayChoiceSubsystem.generated.h"

class UCrewRelayChoiceWidget;

/**
 * Shows the choice of the crew relay (UCrewRelaySubsystem::ShowChoice) and gives the answer back.
 * Texts: game texts CrewRelayChoice.*.
 */
UCLASS()
class CREWRELAYCHOICE_API UCrewRelayChoiceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Called by the screen: the player picked someone. */
	void Choose(FName CrewId);

	/** Called by the screen when the relay went on without it (a loaded save, time ran out). */
	void Close();

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	bool Show(const TArray<FCrewRelayCandidate>& Candidates, float Seconds);

	UPROPERTY(Transient)
	TObjectPtr<UCrewRelayChoiceWidget> Widget;
};
